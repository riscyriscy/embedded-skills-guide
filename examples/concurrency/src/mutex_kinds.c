#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* Part 1: what a second lock by the same thread does for each mutex type.
   Part 2: two threads that take two mutexes in opposite order, with a timed lock that
   backs off. */

static void relock(const char *name, int type)
{
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, type);
    pthread_mutex_t lock;
    pthread_mutex_init(&lock, &attr);
    pthread_mutex_lock(&lock);
    int trylock = pthread_mutex_trylock(&lock);
    printf("%-10s second trylock: %s (%d)\n", name, trylock ? strerror(trylock) : "ok",
           trylock);
    if (type == PTHREAD_MUTEX_ERRORCHECK) {
        int again = pthread_mutex_lock(&lock);
        printf("%-10s second lock:    %s (%d)\n", name, strerror(again), again);
    }
    if (trylock == 0) {
        pthread_mutex_unlock(&lock);
    }
    pthread_mutex_unlock(&lock);
    pthread_mutex_destroy(&lock);
}

static pthread_mutex_t first = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t second = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t meet;

static int lock_for(pthread_mutex_t *m, long milliseconds)
{
    struct timespec limit;
    clock_gettime(CLOCK_REALTIME, &limit);
    limit.tv_nsec += milliseconds * 1000000L;
    limit.tv_sec += limit.tv_nsec / 1000000000L;
    limit.tv_nsec %= 1000000000L;
    return pthread_mutex_timedlock(m, &limit);
}

static void *crossing(void *arg)
{
    int id = *(int *)arg;
    pthread_mutex_t *a = id == 0 ? &first : &second;
    pthread_mutex_t *b = id == 0 ? &second : &first;
    int attempts = 0;
    for (;;) {
        pthread_mutex_lock(a);
        if (attempts == 0) {
            pthread_barrier_wait(&meet);
        }
        attempts++;
        int rc = id == 0 ? lock_for(b, 50) : pthread_mutex_lock(b);
        if (rc == 0) {
            printf("thread %d: got both locks after %d attempt(s)\n", id, attempts);
            pthread_mutex_unlock(b);
            pthread_mutex_unlock(a);
            return NULL;
        }
        printf("thread %d: second lock timed out after 50 ms, ", id);
        printf("released the first\n");
        pthread_mutex_unlock(a);
        usleep(100000);
    }
}

int main(void)
{
    relock("normal", PTHREAD_MUTEX_NORMAL);
    relock("errorcheck", PTHREAD_MUTEX_ERRORCHECK);
    relock("recursive", PTHREAD_MUTEX_RECURSIVE);
    pthread_barrier_init(&meet, NULL, 2);
    pthread_t thread[2];
    int id[2] = {0, 1};
    for (int i = 0; i < 2; i++) {
        pthread_create(&thread[i], NULL, crossing, &id[i]);
    }
    for (int i = 0; i < 2; i++) {
        pthread_join(thread[i], NULL);
    }
    return 0;
}
