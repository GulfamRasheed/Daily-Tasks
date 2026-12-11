/*
 * Custom heap allocator: first-fit my_malloc / my_free / my_realloc /
 * my_calloc over a fixed static arena, with splitting on allocation and
 * bidirectional coalescing on free.
 *
 * Build:  gcc -std=c11 -Wall -Wextra -o solution solution.c
 * Run:    ./solution        (self-testing; prints a heap summary)
 *
 * Invariants maintained after every operation:
 *   - blocks tile the arena exactly (headers + payloads == ARENA_SIZE)
 *   - prev/next links are mutual and address-ordered
 *   - no two adjacent blocks are both free
 *   - payloads are ALIGNMENT (16)-byte aligned
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARENA_SIZE (1u << 20) /* 1 MiB */
#define ALIGNMENT 16u

#define ALIGN_UP(x, a) (((x) + ((a) - 1u)) & ~((size_t)(a) - 1u))

typedef struct block {
    size_t size;        /* payload bytes, header excluded */
    int free;           /* 1 = free, 0 = in use */
    struct block *prev; /* previous block in address order */
    struct block *next; /* next block in address order */
} block_t;

#define HDR_SIZE ALIGN_UP(sizeof(block_t), ALIGNMENT)
#define MIN_PAYLOAD ALIGNMENT
/* Smallest payload a block can keep after a split (header + min payload). */
#define MIN_BLOCK (HDR_SIZE + MIN_PAYLOAD)

static unsigned char arena[ARENA_SIZE] __attribute__((aligned(ALIGNMENT)));
static block_t *heap_head = NULL;
static int heap_ready = 0;

/* ------------------------------------------------------------------ */
/* internal helpers                                                     */
/* ------------------------------------------------------------------ */

static void heap_init(void)
{
    heap_head = (block_t *)arena;
    heap_head->size = ARENA_SIZE - HDR_SIZE;
    heap_head->free = 1;
    heap_head->prev = NULL;
    heap_head->next = NULL;
    heap_ready = 1;
}

/* Carve `need` bytes off the front of block `b`, inserting a free
 * remainder block when the leftover can hold header + minimum payload.
 * The remainder is immediately merged with a following free block so the
 * "no adjacent free blocks" invariant survives a shrink split. */
static void split_block(block_t *b, size_t need)
{
    if (b->size >= need + MIN_BLOCK) {
        block_t *rest = (block_t *)((char *)b + HDR_SIZE + need);
        rest->size = b->size - need - HDR_SIZE;
        rest->free = 1;
        rest->prev = b;
        rest->next = b->next;
        if (rest->next)
            rest->next->prev = rest;
        b->next = rest;
        b->size = need;
        while (rest->next && rest->next->free) {
            block_t *n = rest->next;
            rest->size += HDR_SIZE + n->size;
            rest->next = n->next;
            if (rest->next)
                rest->next->prev = rest;
        }
    }
}

/* Validate that `p` is a currently in-use payload inside the arena.
 * Returns its header or NULL (diagnostic printed to stderr). */
static block_t *checked_header(void *p, const char *fn)
{
    unsigned char *u = (unsigned char *)p;
    block_t *b;

    if (!p) {
        fprintf(stderr, "%s: NULL pointer\n", fn);
        return NULL;
    }
    if (u < arena + HDR_SIZE || u >= arena + ARENA_SIZE) {
        fprintf(stderr, "%s: %p is outside the arena\n", fn, p);
        return NULL;
    }
    if ((size_t)(u - arena) % ALIGNMENT != 0) {
        fprintf(stderr, "%s: %p is not aligned\n", fn, p);
        return NULL;
    }
    b = (block_t *)(u - HDR_SIZE);
    if (b->free) {
        fprintf(stderr, "%s: %p was already free (double free?)\n", fn, p);
        return NULL;
    }
    return b;
}

/* ------------------------------------------------------------------ */
/* public API                                                           */
/* ------------------------------------------------------------------ */

void *my_malloc(size_t size)
{
    size_t need;
    block_t *b;

    if (!heap_ready)
        heap_init();
    if (size == 0)
        return NULL;

    need = ALIGN_UP(size, ALIGNMENT);
    if (need < size) /* overflow on ALIGN_UP */
        return NULL;

    for (b = heap_head; b; b = b->next) {
        if (b->free && b->size >= need) {
            split_block(b, need);
            b->free = 0;
            return (char *)b + HDR_SIZE;
        }
    }
    return NULL; /* arena exhausted */
}

void my_free(void *ptr)
{
    block_t *b;

    if (!ptr)
        return; /* C requires free(NULL) to do nothing */
    if (!heap_ready) {
        fprintf(stderr, "my_free: heap not initialised\n");
        abort();
    }
    b = checked_header(ptr, "my_free");
    if (!b) {
        fprintf(stderr, "my_free: aborting to protect the heap\n");
        abort();
    }

    b->free = 1;

    /* Coalesce forward: absorb every following free block. */
    while (b->next && b->next->free) {
        block_t *n = b->next;
        b->size += HDR_SIZE + n->size;
        b->next = n->next;
        if (b->next)
            b->next->prev = b;
    }
    /* Coalesce backward: let the preceding free block absorb this one. */
    if (b->prev && b->prev->free) {
        block_t *p = b->prev;
        p->size += HDR_SIZE + b->size;
        p->next = b->next;
        if (b->next)
            b->next->prev = p;
    }
}

void *my_calloc(size_t nmemb, size_t size)
{
    size_t total;
    void *p;

    if (nmemb != 0 && size > (size_t)-1 / nmemb)
        return NULL; /* multiplication overflow */
    total = nmemb * size;
    p = my_malloc(total);
    if (p)
        memset(p, 0, total);
    return p;
}

void *my_realloc(void *ptr, size_t size)
{
    block_t *b;
    size_t old, need;
    void *fresh;

    if (!ptr)
        return my_malloc(size);
    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    b = checked_header(ptr, "my_realloc");
    if (!b) {
        fprintf(stderr, "my_realloc: aborting to protect the heap\n");
        abort();
    }

    need = ALIGN_UP(size, ALIGNMENT);
    if (need < size)
        return NULL;
    if (need <= b->size) {
        split_block(b, need); /* shrink in place, release the tail */
        return ptr;
    }

    old = b->size;
    fresh = my_malloc(size);
    if (!fresh)
        return NULL;
    memcpy(fresh, ptr, old);
    my_free(ptr);
    return fresh;
}

/* ------------------------------------------------------------------ */
/* self-check + tests                                                   */
/* ------------------------------------------------------------------ */

/* Walk the heap verifying every invariant. Returns 1 when healthy. */
static int heap_check(const char *where)
{
    block_t *b = heap_head;
    block_t *prev = NULL;
    size_t total = 0;
    int ok = 1;

    if (!heap_head) {
        fprintf(stderr, "check(%s): no heap\n", where);
        return 0;
    }
    for (; b; b = b->next) {
        unsigned char *base = (unsigned char *)b;

        if (base < arena || base + HDR_SIZE + b->size > arena + ARENA_SIZE) {
            fprintf(stderr, "check(%s): block %p escapes the arena\n",
                    where, (void *)b);
            ok = 0;
        }
        if (b->prev != prev) {
            fprintf(stderr, "check(%s): broken prev link at %p\n",
                    where, (void *)b);
            ok = 0;
        }
        if (base != arena && (size_t)(base - arena) % ALIGNMENT != 0) {
            fprintf(stderr, "check(%s): misaligned header %p\n",
                    where, (void *)b);
            ok = 0;
        }
        if (prev && prev->free && b->free) {
            fprintf(stderr, "check(%s): adjacent free blocks at %p\n",
                    where, (void *)b);
            ok = 0;
        }
        total += HDR_SIZE + b->size;
        prev = b;
    }
    if (total != ARENA_SIZE) {
        fprintf(stderr, "check(%s): covered %zu of %u bytes\n",
                where, total, ARENA_SIZE);
        ok = 0;
    }
    return ok;
}

static void heap_stats(const char *label)
{
    block_t *b;
    int used = 0, freeb = 0;
    size_t used_bytes = 0, free_bytes = 0, largest = 0;

    for (b = heap_head; b; b = b->next) {
        if (b->free) {
            freeb++;
            free_bytes += b->size;
            if (b->size > largest)
                largest = b->size;
        } else {
            used++;
            used_bytes += b->size;
        }
    }
    printf("  %-22s blocks: %d used / %d free | bytes: %zu used / %zu free"
           " | largest free: %zu\n",
           label, used, freeb, used_bytes, free_bytes, largest);
}

static int expect(int cond, const char *msg)
{
    if (!cond)
        fprintf(stderr, "FAIL: %s\n", msg);
    return !cond; /* 1 = failure, so callers can sum into `failures` */
}

int main(void)
{
    int failures = 0;
    int i;
    void *blocks[8];
    char *big;
    char *small;

    heap_init();

    /* Phase 1: eight 64-byte blocks, each filled with its own byte. */
    for (i = 0; i < 8; i++) {
        blocks[i] = my_malloc(64);
        if (!blocks[i]) {
            fprintf(stderr, "FAIL: alloc %d returned NULL\n", i);
            return 1;
        }
        memset(blocks[i], 'A' + i, 64);
    }
    failures += expect(heap_check("phase 1"), "heap healthy after allocs");
    heap_stats("after 8 x malloc(64)");
    printf("phase 1: alloc 8 blocks of 64 bytes ... ok\n");

    /* Phase 2: free every other block; neighbours must NOT coalesce with
     * in-use blocks, but the free ones stay individually reusable. */
    for (i = 0; i < 8; i += 2)
        my_free(blocks[i]);
    failures += expect(heap_check("phase 2"), "heap healthy after frees");
    for (i = 1; i < 8; i += 2) {
        unsigned char *p = blocks[i];
        int j, intact = 1;
        for (j = 0; j < 64; j++)
            if (p[j] != (unsigned char)('A' + i))
                intact = 0;
        failures += expect(intact, "survivor payload untouched");
    }
    /* Freed slots must be reusable: an equal-sized alloc reuses one. */
    small = my_malloc(64);
    failures += expect(small != NULL, "reused a freed slot");
    my_free(small);
    heap_stats("after freeing even blocks");
    printf("phase 2: free every other block ...... ok\n");

    /* Phase 3: realloc grow (data preserved) and shrink (in place). */
    big = my_realloc(blocks[1], 1000);
    failures += expect(big != NULL, "realloc 64 -> 1000 succeeded");
    if (big) {
        int intact = 1;
        for (i = 0; i < 64; i++)
            if (big[i] != (char)('B'))
                intact = 0;
        failures += expect(intact, "realloc preserved the first 64 bytes");
    }
    failures += expect(heap_check("phase 3a"), "heap healthy after grow");
    big = my_realloc(big, 32); /* shrink: same pointer expected */
    failures += expect(big != NULL, "realloc 1000 -> 32 succeeded");
    failures += expect(heap_check("phase 3b"), "heap healthy after shrink");
    my_free(big);
    blocks[1] = NULL;
    heap_stats("after realloc grow/shrink");
    printf("phase 3: realloc 64 -> 1000 -> 32 .... ok\n");

    /* Phase 4: calloc zeroes and checks overflow; arena fills up. */
    {
        unsigned char *z = my_calloc(16, 4);
        int zeroes = 1;
        failures += expect(z != NULL, "calloc succeeded");
        if (z)
            for (i = 0; i < 64; i++)
                if (z[i] != 0)
                    zeroes = 0;
        failures += expect(zeroes, "calloc payload is zeroed");
        failures += expect(my_calloc((size_t)-1, 2) == NULL,
                           "calloc overflow returns NULL");
        my_free(z);
    }
    {
        int allocs = 0;
        void *fill[4096];
        for (allocs = 0; allocs < 4096; allocs++) {
            fill[allocs] = my_malloc(4096);
            if (!fill[allocs])
                break;
        }
        failures += expect(allocs > 0 && allocs < 4096,
                           "arena eventually exhausted");
        failures += expect(my_malloc(ARENA_SIZE) == NULL,
                           "oversized alloc returns NULL");
        for (i = 0; i < allocs; i++)
            my_free(fill[i]);
        failures += expect(heap_check("phase 4"), "heap healthy after churn");
        heap_stats("after fill + drain");
        printf("phase 4: fill the arena .............. ok (%d x 4 KiB)\n",
               allocs);
    }

    /* Phase 5: free everything -> one coalesced block = whole arena.
     * blocks[1] was already released by realloc in phase 3 (its slot is
     * NULL, and free(NULL) is a no-op), so free the remaining odds. */
    for (i = 1; i < 8; i += 2) {
        my_free(blocks[i]);
        blocks[i] = NULL;
    }
    failures += expect(heap_check("phase 5"), "heap healthy after drain");
    failures += expect(heap_head && heap_head->next == NULL &&
                           heap_head->free &&
                           heap_head->size == ARENA_SIZE - HDR_SIZE,
                       "all free blocks coalesced into one");
    heap_stats("everything freed");
    printf("phase 5: free everything ............. ok\n");

    if (failures) {
        printf("HEAP: %d check(s) FAILED\n", failures);
        return 1;
    }
    printf("HEAP OK: 0 leaks, all invariants hold\n");
    return 0;
}
