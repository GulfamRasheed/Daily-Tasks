/*
 * Fixed-size thread pool — FIFO task queue, graceful shutdown, self-verified.
 *
 * Portable implementation: Win32 (CRITICAL_SECTION + CONDITION_VARIABLE +
 * CreateThread) on Windows, POSIX pthreads elsewhere.
 *
 *   Windows (MSVC):  cl /W4 /WX solution.c  &&  solution.exe
 *   POSIX:           gcc -std=c11 -Wall -Wextra -pthread solution.c -o solution
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef CRITICAL_SECTION mutex_t;
typedef CONDITION_VARIABLE cond_t;
typedef HANDLE thread_t;
typedef DWORD thread_ret_t;
#define THREAD_CALL WINAPI
#define THREAD_RETURN 0

static void mutex_init(mutex_t *m) { InitializeCriticalSection(m); }
static void mutex_destroy(mutex_t *m) { DeleteCriticalSection(m); }
static void mutex_lock(mutex_t *m) { EnterCriticalSection(m); }
static void mutex_unlock(mutex_t *m) { LeaveCriticalSection(m); }
static void cond_init(cond_t *c) { InitializeConditionVariable(c); }
static void cond_destroy(cond_t *c) { (void)c; }
static void cond_wait(cond_t *c, mutex_t *m) { SleepConditionVariableCS(c, m, INFINITE); }
static void cond_signal(cond_t *c) { WakeConditionVariable(c); }
static void cond_broadcast(cond_t *c) { WakeAllConditionVariable(c); }

static int thread_create(thread_t *t, thread_ret_t (THREAD_CALL *fn)(void *), void *arg)
{
    *t = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)fn, arg, 0, NULL);
    return *t == NULL ? -1 : 0;
}

static int thread_join(thread_t t)
{
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
    return 0;
}

#else /* POSIX */

#include <pthread.h>

typedef pthread_mutex_t mutex_t;
typedef pthread_cond_t cond_t;
typedef pthread_t thread_t;
typedef void *thread_ret_t;
#define THREAD_CALL
#define THREAD_RETURN NULL

static void mutex_init(mutex_t *m) { pthread_mutex_init(m, NULL); }
static void mutex_destroy(mutex_t *m) { pthread_mutex_destroy(m); }
static void mutex_lock(mutex_t *m) { pthread_mutex_lock(m); }
static void mutex_unlock(mutex_t *m) { pthread_mutex_unlock(m); }
static void cond_init(cond_t *c) { pthread_cond_init(c, NULL); }
static void cond_destroy(cond_t *c) { pthread_cond_destroy(c); }
static void cond_wait(cond_t *c, mutex_t *m) { pthread_cond_wait(c, m); }
static void cond_signal(cond_t *c) { pthread_cond_signal(c); }
static void cond_broadcast(cond_t *c) { pthread_cond_broadcast(c); }

static int thread_create(thread_t *t, thread_ret_t (*fn)(void *), void *arg)
{
    return pthread_create(t, NULL, fn, arg);
}

static int thread_join(thread_t t) { return pthread_join(t, NULL); }

#endif

/* ------------------------------ constants ------------------------------ */

#define NUM_WORKERS        4
#define NUM_PRODUCERS      4
#define TASKS_PER_PRODUCER 10
#define QUEUE_CAPACITY     (NUM_PRODUCERS * TASKS_PER_PRODUCER)

/* ------------------------------ task type ------------------------------ */

typedef void (*task_fn_t)(void *);

typedef struct {
    task_fn_t fn;
    void *arg;
} task_t;

/* --------------------------- shared pool state ------------------------- */

static mutex_t lock;
static cond_t can_work;

static task_t queue[QUEUE_CAPACITY];
static int q_head = 0;
static int q_count = 0;
static int shutdown_flag = 0;

static thread_t workers[NUM_WORKERS];

/* verification counters (guarded by lock) */
static long submitted = 0;
static long executed = 0;
static long duplicates = 0;

/* ------------------------------- pool API ------------------------------ */

static int pool_submit(task_fn_t fn, void *arg)
{
    mutex_lock(&lock);
    if (shutdown_flag || q_count == QUEUE_CAPACITY) {
        mutex_unlock(&lock);
        return -1;
    }
    int tail = (q_head + q_count) % QUEUE_CAPACITY;
    queue[tail].fn = fn;
    queue[tail].arg = arg;
    q_count++;
    submitted++;
    cond_signal(&can_work);          /* one task -> wake one worker */
    mutex_unlock(&lock);
    return 0;
}

static void pool_shutdown(void)
{
    mutex_lock(&lock);
    shutdown_flag = 1;
    cond_broadcast(&can_work);       /* ALL idle workers must re-check */
    mutex_unlock(&lock);
    for (int i = 0; i < NUM_WORKERS; i++)
        thread_join(workers[i]);
}

/* ----------------------------- worker body ----------------------------- */

static thread_ret_t THREAD_CALL worker_thread(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&lock);
        while (q_count == 0 && !shutdown_flag)
            cond_wait(&can_work, &lock);
        if (q_count == 0 && shutdown_flag) {
            /* queue drained and no more work will arrive: exit */
            mutex_unlock(&lock);
            break;
        }
        task_t task = queue[q_head];
        q_head = (q_head + 1) % QUEUE_CAPACITY;
        q_count--;
        mutex_unlock(&lock);

        task.fn(task.arg);           /* run OUTSIDE the lock */

        mutex_lock(&lock);
        executed++;
        mutex_unlock(&lock);
    }
    return THREAD_RETURN;
}

/* ---------------------------- demo tasks ------------------------------- */

typedef struct {
    int id;
    int run_count;                   /* must end up exactly 1 */
} demo_task_t;

static void demo_task(void *arg)
{
    demo_task_t *t = (demo_task_t *)arg;

    mutex_lock(&lock);
    t->run_count++;
    if (t->run_count > 1)
        duplicates++;
    mutex_unlock(&lock);

    printf("[worker-task] ran task %2d (runs=%d)\n", t->id, t->run_count);
    free(t);
}

/* ------------------------------ producers ------------------------------ */

typedef struct {
    int producer_id;
    int base_index;
} producer_arg_t;

static thread_ret_t THREAD_CALL producer_thread(void *arg)
{
    producer_arg_t *p = (producer_arg_t *)arg;
    for (int i = 0; i < TASKS_PER_PRODUCER; i++) {
        demo_task_t *t = (demo_task_t *)malloc(sizeof *t);
        if (t == NULL) {
            fprintf(stderr, "OOM\n");
            exit(1);
        }
        t->id = p->base_index + i;
        t->run_count = 0;
        if (pool_submit(demo_task, t) != 0) {
            fprintf(stderr, "submit failed for task %d\n", t->id);
            free(t);
            exit(1);
        }
    }
    return THREAD_RETURN;
}

/* -------------------------------- main --------------------------------- */

int main(void)
{
    mutex_init(&lock);
    cond_init(&can_work);

    for (int i = 0; i < NUM_WORKERS; i++) {
        if (thread_create(&workers[i], worker_thread, NULL) != 0) {
            fprintf(stderr, "failed to create worker %d\n", i);
            return 1;
        }
    }

    printf("=== thread pool demo: %d workers, %d producers x %d tasks ===\n",
           NUM_WORKERS, NUM_PRODUCERS, TASKS_PER_PRODUCER);

    thread_t producers[NUM_PRODUCERS];
    producer_arg_t pargs[NUM_PRODUCERS];
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pargs[i].producer_id = i;
        pargs[i].base_index = i * TASKS_PER_PRODUCER;
        if (thread_create(&producers[i], producer_thread, &pargs[i]) != 0) {
            fprintf(stderr, "failed to create producer %d\n", i);
            return 1;
        }
    }
    for (int i = 0; i < NUM_PRODUCERS; i++)
        thread_join(producers[i]);

    pool_shutdown();

    long expect = (long)NUM_PRODUCERS * TASKS_PER_PRODUCER;
    mutex_lock(&lock);
    long lost = submitted - executed;
    int dup = (int)duplicates;
    mutex_unlock(&lock);

    printf("\n=== summary ===\n");
    printf("tasks submitted : %ld\n", submitted);
    printf("tasks executed  : %ld\n", executed);
    printf("duplicate runs  : %d\n", dup);
    printf("lost tasks      : %ld\n", lost);

    int ok = (submitted == expect) && (executed == expect)
          && (lost == 0) && (dup == 0);
    printf("RESULT: %s\n", ok ? "PASS" : "FAIL");

    cond_destroy(&can_work);
    mutex_destroy(&lock);
    return ok ? 0 : 1;
}
