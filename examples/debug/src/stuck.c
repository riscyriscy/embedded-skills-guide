/* Two threads share a table of readings and a log, each with its own lock. With the argument hang,
   the threads take the two locks in opposite orders and stop for ever. With the argument check, the
   writer adds more readings than the table holds, and assert ends the process with SIGABRT. */
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TABLE_SIZE 4

static struct {
    uint16_t value[TABLE_SIZE];
    unsigned count;
} table;

static pthread_mutex_t table_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t both_hold_one;

static void store(uint16_t reading)
{
    assert(table.count < TABLE_SIZE);
    table.value[table.count++] = reading;
}

static void *writer(void *arg)
{
    if (strcmp(arg, "check") == 0) {
        for (uint16_t reading = 100; reading < 110; reading++) {
            store(reading);
        }
        return NULL;
    }
    pthread_mutex_lock(&table_lock);
    pthread_barrier_wait(&both_hold_one);
    pthread_mutex_lock(&log_lock);
    return NULL;
}

static void *reporter(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&log_lock);
    pthread_barrier_wait(&both_hold_one);
    pthread_mutex_lock(&table_lock);
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s hang|check\n", argv[0]);
        return 2;
    }
    pthread_t one;
    pthread_t two;
    pthread_barrier_init(&both_hold_one, NULL, 2);
    pthread_create(&one, NULL, writer, argv[1]);
    if (strcmp(argv[1], "hang") == 0) {
        pthread_create(&two, NULL, reporter, NULL);
        pthread_join(two, NULL);
    }
    pthread_join(one, NULL);
    return 0;
}
