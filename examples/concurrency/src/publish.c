#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

/* One thread fills a structure and then sets a flag. The other waits for the flag and
   reads the structure. Build with -DORDER_RELAXED for relaxed operations on the flag,
   or with -DORDER_SEQ_CST for the default order. Without either, the store releases
   and the load acquires. */

#if defined(ORDER_RELAXED)
#define STORE_ORDER memory_order_relaxed
#define LOAD_ORDER  memory_order_relaxed
#elif defined(ORDER_SEQ_CST)
#define STORE_ORDER memory_order_seq_cst
#define LOAD_ORDER  memory_order_seq_cst
#else
#define STORE_ORDER memory_order_release
#define LOAD_ORDER  memory_order_acquire
#endif

typedef struct {
    int32_t temperature;
    int32_t humidity;
    uint32_t sequence;
} reading_t;

static reading_t reading;
static atomic_int ready;

void publish(int32_t temperature, int32_t humidity)
{
    reading.temperature = temperature;
    reading.humidity = humidity;
    reading.sequence = 1u;
    atomic_store_explicit(&ready, 1, STORE_ORDER);
}

int consume(reading_t *out)
{
    if (atomic_load_explicit(&ready, LOAD_ORDER) == 0) {
        return 0;
    }
    *out = reading;
    return 1;
}

#ifndef NO_MAIN
static void *producer(void *arg)
{
    (void)arg;
    publish(215, 480);
    return NULL;
}

int main(void)
{
    pthread_t thread;
    pthread_create(&thread, NULL, producer, NULL);
    reading_t seen;
    while (!consume(&seen)) {
    }
    pthread_join(thread, NULL);
    printf("temperature %d, humidity %d, sequence %u\n", (int)seen.temperature,
           (int)seen.humidity, (unsigned)seen.sequence);
    return 0;
}
#endif
