/*
 * Readers-Writers monitor — fair (writers-preference, no starvation) variant.
 *
 * Portable implementation: Win32 (CRITICAL_SECTION + CONDITION_VARIABLE +
 * CreateThread) on Windows, POSIX pthreads elsewhere.
 *
 *   Windows (MSVC):  cl /W4 /WX solution.c  &&  solution.exe
 *   POSIX:           gcc -std=c11 -Wall -Wextra -pthread solution.c -o solution
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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
static void sleep_ms(unsigned ms) { Sleep(ms); }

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
#include <time.h>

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

static void sleep_ms(unsigned ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000u;
    ts.tv_nsec = (long)(ms % 1000u) * 1000000L;
    nanosleep(&ts, NULL);
}

static int thread_create(thread_t *t, thread_ret_t (*fn)(void *), void *arg)
{
    return pthread_create(t, NULL, fn, arg);
}

static int thread_join(thread_t t) { return pthread_join(t, NULL); }

#endif

#define NUM_READERS 6
#define NUM_WRITERS 3
#define OPS_PER_THREAD 4

/* ---- shared monitor state (guarded by lock) ---- */
static mutex_t lock;
static cond_t can_read;
static cond_t can_write;

static int readers = 0;          /* readers currently inside the CS       */
static int writers = 0;          /* writers currently inside the CS       */
static int waiting_writers = 0;  /* blocked writers: prevent reader bias  */

/* ---- observation / verification counters ---- */
static int active_readers = 0;
static int active_writers = 0;
static int max_readers_in_cs = 0;
static int max_writers_in_cs = 0;
static long total_reads = 0;
static long total_writes = 0;
static int violations = 0;
static int shared_resource = 0;  /* the "database" value                  */

/* ------------------------- monitor interface ------------------------- */

static void reader_enter(int id)
{
    mutex_lock(&lock);
    while (writers > 0 || waiting_writers > 0)
        cond_wait(&can_read, &lock);
    readers++;
    active_readers++;
    if (active_readers > max_readers_in_cs)
        max_readers_in_cs = active_readers;
    if (writers != 0)
        violations++;
    printf("[reader %2d] enter (readers=%d, writers=%d) value=%d\n",
           id, readers, writers, shared_resource);
    mutex_unlock(&lock);
}

static void reader_exit(int id)
{
    mutex_lock(&lock);
    readers--;
    active_readers--;
    printf("[reader %2d] exit  (readers=%d, writers=%d)\n",
           id, readers, writers);
    if (readers == 0) {
        if (waiting_writers > 0)
            cond_signal(&can_write);   /* queued writer gets the resource  */
        else
            cond_broadcast(&can_read); /* wake every queued reader          */
    }
    mutex_unlock(&lock);
}

static void writer_enter(int id)
{
    mutex_lock(&lock);
    waiting_writers++;
    while (readers > 0 || writers > 0)
        cond_wait(&can_write, &lock);
    waiting_writers--;
    writers++;
    active_writers++;
    if (active_writers > max_writers_in_cs)
        max_writers_in_cs = active_writers;
    if (writers != 1 || readers != 0)
        violations++;
    printf("[writer %2d] enter (readers=%d, writers=%d) writing %d\n",
           id, readers, writers, shared_resource + 1);
    mutex_unlock(&lock);
}

static void writer_exit(int id)
{
    mutex_lock(&lock);
    writers--;
    active_writers--;
    printf("[writer %2d] exit  (readers=%d, writers=%d)\n",
           id, readers, writers);
    if (waiting_writers > 0)
        cond_signal(&can_write);    /* writers get priority                */
    else
        cond_broadcast(&can_read);  /* otherwise hand over to readers      */
    mutex_unlock(&lock);
}

/* --------------------------- thread bodies --------------------------- */

static thread_ret_t THREAD_CALL reader_thread(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < OPS_PER_THREAD; i++) {
        reader_enter(id);
        sleep_ms((unsigned)(5 + rand() % 10));   /* read duration  */
        mutex_lock(&lock);
        total_reads++;
        mutex_unlock(&lock);
        reader_exit(id);
        sleep_ms((unsigned)(rand() % 5));
    }
    return THREAD_RETURN;
}

static thread_ret_t THREAD_CALL writer_thread(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < OPS_PER_THREAD; i++) {
        writer_enter(id);
        sleep_ms((unsigned)(5 + rand() % 10));   /* write duration */
        mutex_lock(&lock);
        shared_resource++;
        total_writes++;
        mutex_unlock(&lock);
        writer_exit(id);
        sleep_ms((unsigned)(rand() % 5));
    }
    return THREAD_RETURN;
}

int main(void)
{
    srand((unsigned)time(NULL));
    mutex_init(&lock);
    cond_init(&can_read);
    cond_init(&can_write);

    thread_t readers_thr[NUM_READERS];
    thread_t writers_thr[NUM_WRITERS];
    int reader_ids[NUM_READERS];
    int writer_ids[NUM_WRITERS];

    for (int i = 0; i < NUM_READERS; i++) {
        reader_ids[i] = i + 1;
        if (thread_create(&readers_thr[i], reader_thread, &reader_ids[i]) != 0) {
            fprintf(stderr, "failed to create reader thread %d\n", i + 1);
            return 1;
        }
    }
    for (int i = 0; i < NUM_WRITERS; i++) {
        writer_ids[i] = i + 1;
        if (thread_create(&writers_thr[i], writer_thread, &writer_ids[i]) != 0) {
            fprintf(stderr, "failed to create writer thread %d\n", i + 1);
            return 1;
        }
    }

    for (int i = 0; i < NUM_READERS; i++)
        thread_join(readers_thr[i]);
    for (int i = 0; i < NUM_WRITERS; i++)
        thread_join(writers_thr[i]);

    printf("\n=== summary ===\n");
    printf("read ops  : %ld\n", total_reads);
    printf("write ops : %ld\n", total_writes);
    printf("final value: %d (expect %d)\n", shared_resource, total_writes);
    printf("max concurrent readers in CS : %d (expect >= 1)\n", max_readers_in_cs);
    printf("max concurrent writers in CS : %d (expect == 1)\n", max_writers_in_cs);

    int ok = violations == 0
          && max_writers_in_cs == 1
          && max_readers_in_cs >= 1
          && shared_resource == total_writes
          && active_readers == 0
          && active_writers == 0;
    printf("violations: %d\n", violations);
    printf("RESULT: %s\n", ok ? "PASS" : "FAIL");

    mutex_destroy(&lock);
    cond_destroy(&can_read);
    cond_destroy(&can_write);
    return ok ? 0 : 1;
}
