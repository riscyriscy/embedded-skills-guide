#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* Priority inversion on one processor with three SCHED_FIFO threads: low (10) holds a
   mutex for 200 ms of processor time, high (30) wants it, and medium (20) needs the
   processor for 400 ms. The argument is the protocol of the mutex: none, inherit or
   protect. The main thread has priority 40, starts the three threads at 0, 50 and
   100 ms, and prints at the end. */

#define LOW_PRIO    10
#define MEDIUM_PRIO 20
#define HIGH_PRIO   30

static pthread_mutex_t lock;
static struct timespec origin;
static double started[3], finished[3], locked_at;

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)(t.tv_sec - origin.tv_sec) * 1000.0 +
           (double)(t.tv_nsec - origin.tv_nsec) / 1e6;
}

static void burn(double milliseconds)
{
    struct timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    double end = (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6 + milliseconds;
    do {
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    } while ((double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6 < end);
}

static void *low(void *arg)
{
    (void)arg;
    started[0] = now_ms();
    pthread_mutex_lock(&lock);
    burn(200.0);
    finished[0] = now_ms();
    pthread_mutex_unlock(&lock);
    return NULL;
}

static void *medium(void *arg)
{
    (void)arg;
    started[1] = now_ms();
    burn(400.0);
    finished[1] = now_ms();
    return NULL;
}

static void *high(void *arg)
{
    (void)arg;
    started[2] = now_ms();
    pthread_mutex_lock(&lock);
    locked_at = now_ms();
    pthread_mutex_unlock(&lock);
    finished[2] = now_ms();
    return NULL;
}

static pthread_t start(void *(*function)(void *), int priority)
{
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    struct sched_param param = {.sched_priority = priority};
    pthread_attr_setschedparam(&attr, &param);
    pthread_t thread;
    int rc = pthread_create(&thread, &attr, function, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(rc));
        _exit(1);
    }
    return thread;
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "none";
    cpu_set_t cpus;
    CPU_ZERO(&cpus);
    CPU_SET(0, &cpus);
    sched_setaffinity(0, sizeof cpus, &cpus);
    struct sched_param self = {.sched_priority = 40};
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &self);

    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    if (strcmp(mode, "inherit") == 0) {
        pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);
    } else if (strcmp(mode, "protect") == 0) {
        pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_PROTECT);
        pthread_mutexattr_setprioceiling(&attr, HIGH_PRIO);
    }
    pthread_mutex_init(&lock, &attr);

    clock_gettime(CLOCK_MONOTONIC, &origin);
    pthread_t t_low = start(low, LOW_PRIO);
    usleep(50000);
    pthread_t t_high = start(high, HIGH_PRIO);
    usleep(50000);
    pthread_t t_medium = start(medium, MEDIUM_PRIO);
    pthread_join(t_low, NULL);
    pthread_join(t_high, NULL);
    pthread_join(t_medium, NULL);
    printf("%-8s low releases at %3.0f ms, high locks at %3.0f ms, ", mode, finished[0],
           locked_at);
    printf("medium ends at %3.0f ms\n", finished[1]);
    return 0;
}
