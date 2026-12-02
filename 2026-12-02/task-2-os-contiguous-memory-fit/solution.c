/*
 * Contiguous memory allocation simulator: First Fit / Best Fit / Worst Fit
 * with block splitting and free-block coalescing.
 *
 * Input (stdin):
 *   mem_size n_ops
 *   then n_ops lines, each either:  A <pid> <size>   or   F <pid>
 *
 * Output: for each of the three policies - the allocation trace, the final
 * memory map and statistics - followed by a comparison table.
 *
 * Build (gcc):   gcc -std=c11 -O2 -Wall -Wextra -o memfit solution.c
 * Build (MSVC):  cl /nologo /W4 /O2 solution.c
 * Run:           memfit < input.txt
 */

#define _CRT_SECURE_NO_WARNINGS   /* allow scanf under MSVC */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BLOCKS 256
#define MAX_OPS    256
#define MAX_PID    999
#define SPLIT_MIN  32   /* keep a leftover only if it is at least this big;
                           otherwise the whole block is given to the process */

typedef struct {
    int start;   /* first address of the block            */
    int size;    /* length in units                        */
    int free;    /* 1 = free block, 0 = owned by a process */
    int pid;     /* owning process id, -1 when free        */
} Block;

typedef struct {
    Block b[MAX_BLOCKS];
    int   n;      /* number of blocks                       */
    int   mem;    /* total memory size                      */
} Heap;

typedef struct {
    int alloc;    /* 1 = allocate, 0 = free                 */
    int pid;
    int size;
} Op;

typedef struct {
    int allocs;
    int frees;
    int fails;
    int int_frag;      /* internal fragmentation handed out  */
    int free_bytes;
    int free_blocks;
    int largest_free;
    int bad_layout;    /* 1 if the block invariants broke     */
} Stats;

enum { FIT_FIRST = 0, FIT_BEST = 1, FIT_WORST = 2 };

static const char *const POLICY_NAME[3] = { "First Fit", "Best Fit", "Worst Fit" };

/* -------------------------------------------------------------------- */

static void heap_init(Heap *h, int mem)
{
    h->mem = mem;
    h->n = 1;
    h->b[0].start = 0;
    h->b[0].size = mem;
    h->b[0].free = 1;
    h->b[0].pid = -1;
}

/* Blocks must tile [0, mem) exactly, have positive sizes and no two
 * adjacent free blocks (coalescing keeps that invariant true). */
static int heap_ok(const Heap *h)
{
    int at = 0, i;

    for (i = 0; i < h->n; i++) {
        if (h->b[i].start != at || h->b[i].size <= 0)
            return 0;
        if (i > 0 && h->b[i - 1].free && h->b[i].free)
            return 0;
        at += h->b[i].size;
    }
    return at == h->mem;
}

static int largest_free(const Heap *h)
{
    int i, m = 0;
    for (i = 0; i < h->n; i++)
        if (h->b[i].free && h->b[i].size > m)
            m = h->b[i].size;
    return m;
}

/* Place `size` units for `pid` under `policy`.
 * Returns the internal fragmentation of the placement, or -1 if it fails. */
static int mem_alloc(Heap *h, int policy, int pid, int size, int *out_start)
{
    int i, best = -1, leftover;

    for (i = 0; i < h->n; i++) {
        const Block *c = &h->b[i];
        if (!c->free || c->size < size)
            continue;
        if (policy == FIT_FIRST) {           /* first free block that fits */
            best = i;
            break;
        }
        if (best < 0) {
            best = i;
            continue;
        }
        if (policy == FIT_BEST) {            /* smallest fitting block      */
            if (c->size < h->b[best].size)
                best = i;
        } else {                             /* largest free block          */
            if (c->size > h->b[best].size)
                best = i;
        }
    }
    if (best < 0)
        return -1;                           /* no block large enough       */

    leftover = h->b[best].size - size;
    if (leftover >= SPLIT_MIN && h->n + 1 <= MAX_BLOCKS) {
        Block tail;
        int cnt = h->n - best - 1;

        tail.start = h->b[best].start + size;
        tail.size = leftover;
        tail.free = 1;
        tail.pid = -1;
        if (cnt > 0)
            memmove(&h->b[best + 2], &h->b[best + 1],
                    (size_t)cnt * sizeof(Block));
        h->n++;
        h->b[best].size = size;
        h->b[best + 1] = tail;
    }

    h->b[best].free = 0;
    h->b[best].pid = pid;
    *out_start = h->b[best].start;
    return h->b[best].size - size;          /* 0 when the block was split  */
}

/* Release every block owned by `pid`, merging it with adjacent free
 * blocks. Returns 1 on success, 0 if the process owns nothing. */
static int mem_free(Heap *h, int pid, int *out_start, int *out_size)
{
    int i, cnt;

    for (i = 0; i < h->n; i++)
        if (!h->b[i].free && h->b[i].pid == pid)
            break;
    if (i == h->n)
        return 0;

    *out_start = h->b[i].start;
    *out_size = h->b[i].size;
    h->b[i].free = 1;
    h->b[i].pid = -1;

    while (i + 1 < h->n && h->b[i].free && h->b[i + 1].free) {  /* right */
        cnt = h->n - i - 2;
        h->b[i].size += h->b[i + 1].size;
        if (cnt > 0)
            memmove(&h->b[i + 1], &h->b[i + 2],
                    (size_t)cnt * sizeof(Block));
        h->n--;
    }
    while (i > 0 && h->b[i - 1].free && h->b[i].free) {          /* left  */
        cnt = h->n - i - 1;
        h->b[i - 1].size += h->b[i].size;
        if (cnt > 0)
            memmove(&h->b[i], &h->b[i + 1], (size_t)cnt * sizeof(Block));
        h->n--;
        i--;
    }
    return 1;
}

static void print_map(const Heap *h)
{
    int i;
    char label[16];

    printf("  Memory map:\n");
    for (i = 0; i < h->n; i++) {
        if (h->b[i].free)
            snprintf(label, sizeof label, "FREE");
        else
            snprintf(label, sizeof label, "P%d", h->b[i].pid);
        printf("    [%5d, %5d)  %s\n",
               h->b[i].start, h->b[i].start + h->b[i].size, label);
    }
}

static Stats run_policy(int policy, int mem, const Op *ops, int nops)
{
    Heap h;
    Stats s;
    int live[MAX_PID + 1];
    int i;

    memset(&s, 0, sizeof s);
    memset(live, 0, sizeof live);
    heap_init(&h, mem);

    printf("=== %s (memory = %d) ===\n", POLICY_NAME[policy], mem);
    for (i = 0; i < nops; i++) {
        if (ops[i].alloc) {
            int start, frag;
            int pid = ops[i].pid, size = ops[i].size;

            printf("  %2d. A  P%-3d %4d -> ", i + 1, pid, size);
            if (live[pid]) {
                printf("FAILED (P%d already has an allocation)\n", pid);
                s.fails++;
                continue;
            }
            frag = mem_alloc(&h, policy, pid, size, &start);
            if (frag < 0) {
                printf("FAILED (largest free block is %d)\n",
                       largest_free(&h));
                s.fails++;
                continue;
            }
            live[pid] = 1;
            s.allocs++;
            s.int_frag += frag;
            printf("placed at [%5d, %5d)  (internal frag %d)\n",
                   start, start + size + frag, frag);
        } else {
            int start = 0, size = 0;

            printf("  %2d. F  P%-3d      -> ", i + 1, ops[i].pid);
            if (!live[ops[i].pid]) {
                printf("FAILED (P%d has no active allocation)\n", ops[i].pid);
                s.fails++;
                continue;
            }
            mem_free(&h, ops[i].pid, &start, &size);
            live[ops[i].pid] = 0;
            s.frees++;
            printf("freed [%5d, %5d)\n", start, start + size);
        }
    }

    print_map(&h);

    for (i = 0; i < h.n; i++) {
        if (h.b[i].free) {
            s.free_bytes += h.b[i].size;
            s.free_blocks++;
        }
    }
    s.largest_free = largest_free(&h);
    s.bad_layout = !heap_ok(&h);

    printf("  allocations=%d  frees=%d  failures=%d  internal_frag=%d\n",
           s.allocs, s.frees, s.fails, s.int_frag);
    printf("  free space=%d in %d block(s), largest free=%d, external_frag=%d\n",
           s.free_bytes, s.free_blocks, s.largest_free,
           s.free_bytes - s.largest_free);
    printf("  layout check: %s\n\n", s.bad_layout ? "FAILED" : "OK");
    return s;
}

int main(void)
{
    static Op ops[MAX_OPS];
    Stats stats[3];
    int mem, nops, i, p, bad = 0;

    if (scanf("%d %d", &mem, &nops) != 2 ||
        mem <= 0 || nops < 0 || nops > MAX_OPS) {
        fprintf(stderr,
                "usage: mem_size n_ops, then n_ops lines of "
                "'A pid size' or 'F pid' (pid 1..%d)\n", MAX_PID);
        return 1;
    }

    for (i = 0; i < nops; i++) {
        char kind;
        Op *o = &ops[i];

        if (scanf(" %c", &kind) != 1) {
            fprintf(stderr, "error: expected operation %d\n", i + 1);
            return 1;
        }
        if (kind == 'A' || kind == 'a') {
            if (scanf("%d %d", &o->pid, &o->size) != 2 ||
                o->pid < 1 || o->pid > MAX_PID ||
                o->size < 1 || o->size > mem) {
                fprintf(stderr,
                        "error: bad allocation on operation %d "
                        "(pid 1..%d, size 1..%d)\n",
                        i + 1, MAX_PID, mem);
                return 1;
            }
            o->alloc = 1;
        } else if (kind == 'F' || kind == 'f') {
            if (scanf("%d", &o->pid) != 1 || o->pid < 1 || o->pid > MAX_PID) {
                fprintf(stderr, "error: bad free on operation %d\n", i + 1);
                return 1;
            }
            o->alloc = 0;
            o->size = 0;
        } else {
            fprintf(stderr, "error: unknown operation '%c' on line %d\n",
                    kind, i + 1);
            return 1;
        }
    }

    for (p = 0; p < 3; p++) {
        stats[p] = run_policy(p, mem, ops, nops);
        bad |= stats[p].bad_layout;
    }

    printf("=== Comparison ===\n");
    printf("%-10s %7s %7s %9s %12s %12s\n",
           "policy", "allocs", "fails", "int_frag", "largest_free", "ext_frag");
    for (p = 0; p < 3; p++)
        printf("%-10s %7d %7d %9d %12d %12d\n",
               POLICY_NAME[p], stats[p].allocs, stats[p].fails,
               stats[p].int_frag, stats[p].largest_free,
               stats[p].free_bytes - stats[p].largest_free);

    return bad ? 2 : 0;
}
