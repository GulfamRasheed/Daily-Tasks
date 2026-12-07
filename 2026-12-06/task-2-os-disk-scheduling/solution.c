/*
 * Disk head scheduling: FCFS, SSTF, SCAN (elevator), C-SCAN.
 *
 * Input (stdin):
 *   n start direction
 *   r1 r2 ... rn
 * where:
 *   n         number of pending requests (0 <= n <= 1000)
 *   start     initial head position (0 <= start < DISK_CYLINDERS)
 *   direction 0 = toward lower cylinders, 1 = toward higher cylinders
 *   ri        cylinder of request i (0 <= ri < DISK_CYLINDERS)
 *
 * For each algorithm print the service order, the seek sequence cost per
 * step, the total seek distance and the average seek per request.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DISK_CYLINDERS 200
#define MAXN 1000

static int n, start, dir;
static int req[MAXN];
static int used[MAXN];
static int order[MAXN];
static long total;
static int steps;

static int absi(int x) { return x < 0 ? -x : x; }

static void reset_used(void)
{
    memset(used, 0, sizeof(used));
    total = 0;
    steps = 0;
}

static void record(int cyl)
{
    int prev_pos = steps == 0 ? start : order[steps - 1];
    (void)prev_pos;
    order[steps++] = cyl;
    total += absi(cyl - (steps == 1 ? start : order[steps - 2]));
}

static void report(const char *name)
{
    int i;
    printf("%-8s order:", name);
    for (i = 0; i < steps; i++)
        printf(" %d", order[i]);
    printf("\n         total seek = %ld, avg = %.2f per request\n",
           total, n ? (double)total / n : 0.0);
}

/* ---- FCFS: serve requests in arrival order ---- */
static void fcfs(void)
{
    int i;
    reset_used();
    for (i = 0; i < n; i++)
        record(req[i]);
    report("FCFS");
}

/* ---- SSTF: always serve the nearest un-served request ---- */
static void sstf(void)
{
    int i, best, bestd, cur, d;
    reset_used();
    cur = start;
    for (i = 0; i < n; i++) {
        best = -1;
        bestd = DISK_CYLINDERS + 1;
        {
            int j;
            for (j = 0; j < n; j++) {
                if (used[j])
                    continue;
                d = absi(req[j] - cur);
                if (d < bestd) {
                    bestd = d;
                    best = j;
                }
            }
        }
        used[best] = 1;
        record(req[best]);
        cur = req[best];
    }
    report("SSTF");
}

/*
 * SCAN ("elevator"): move in `dir`, serving requests met along the way;
 * if unserved requests remain on the other side of the head's path, travel
 * to the disk boundary (0 or DISK_CYLINDERS-1), reverse, and serve them.
 * C-SCAN: same, but instead of reversing, jump from the boundary back to
 * the opposite boundary and keep going the original direction.
 *
 * Both are driven by one helper with a flag telling whether the return
 * leg changes direction (SCAN) or keeps it (C-SCAN).
 */
static void scan_like(const char *name, int wrap)
{
    int cur, i, guard, any;
    int lo, hi;

    reset_used();
    cur = start;

    for (guard = 0; guard <= n + 2; guard++) {
        /* Serve every un-served request between cur and the far end,
         * stepping in the current direction. */
        any = 0;
        for (;;) {
            int best = -1;
            int bestd = DISK_CYLINDERS + 1;
            for (i = 0; i < n; i++) {
                if (used[i])
                    continue;
                if (dir == 1 && req[i] < cur)
                    continue;
                if (dir == 0 && req[i] > cur)
                    continue;
                d_pick:
                {
                    int d = absi(req[i] - cur);
                    /* nearest request ahead in travel direction wins;
                     * ties broken by lower cylinder for determinism */
                    if (d < bestd || (d == bestd && best >= 0 &&
                                      req[i] < req[best])) {
                        bestd = d;
                        best = i;
                    }
                }
            }
            if (best < 0)
                break;
            used[best] = 1;
            record(req[best]);
            cur = req[best];
            any = 1;
        }

        /* Any un-served request beyond the head in the other direction? */
        {
            int remain = 0;
            for (i = 0; i < n; i++) {
                if (used[i])
                    continue;
                if (dir == 1 && req[i] < cur)
                    remain = 1;
                if (dir == 0 && req[i] > cur)
                    remain = 1;
            }
            if (!remain)
                break;
        }

        /* Travel to the boundary in the current direction. */
        lo = 0;
        hi = DISK_CYLINDERS - 1;
        if (dir == 1) {
            if (cur != hi)
                record(hi);
            cur = hi;
            if (wrap) {
                /* C-SCAN: jump to the low end, keep direction. */
                if (cur != lo)
                    record(lo);
                cur = lo;
            } else {
                dir = 0; /* SCAN: reverse */
            }
        } else {
            if (cur != lo)
                record(lo);
            cur = lo;
            if (wrap) {
                if (cur != hi)
                    record(hi);
                cur = hi;
            } else {
                dir = 1;
            }
        }
    }

    report(name);
    dir = start < DISK_CYLINDERS / 2 ? dir : dir; /* restored by caller */
}

static int read_input(void)
{
    int i;
    if (scanf("%d %d %d", &n, &start, &dir) != 3)
        return 0;
    if (n < 0 || n > MAXN || start < 0 || start >= DISK_CYLINDERS)
        return 0;
    for (i = 0; i < n; i++) {
        if (scanf("%d", &req[i]) != 1)
            return 0;
        if (req[i] < 0 || req[i] >= DISK_CYLINDERS)
            return 0;
    }
    return 1;
}

int main(void)
{
    int saved_dir;

    if (!read_input()) {
        fprintf(stderr, "bad input\n");
        return 1;
    }

    printf("disk = %d cylinders, head = %d, direction = %s\n",
           DISK_CYLINDERS, start, dir ? "up(+)" : "down(-)");
    printf("requests:");
    {
        int i;
        for (i = 0; i < n; i++)
            printf(" %d", req[i]);
    }
    printf("\n\n");

    saved_dir = dir;
    fcfs();

    dir = saved_dir;
    sstf();

    dir = saved_dir;
    scan_like("SCAN", 0);

    dir = saved_dir;
    scan_like("C-SCAN", 1);

    return 0;
}
