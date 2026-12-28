/* Publish and subscribe with a fixed table and no heap. The publisher names no consumer.
   Subscribe at start-up, before the first publish. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TOPIC_MAX_SUBSCRIBERS 3u

struct reading {
    uint32_t seq;
    int16_t temperature; /* tenths of a degree */
};

/* A subscriber is a function and its context. It runs in the context of the publisher, so it
   must be short. One that has to block copies the reading to a queue of its own. */
typedef void (*reading_fn)(void *ctx, const struct reading *r);

struct topic {
    struct {
        reading_fn fn;
        void *ctx;
    } sub[TOPIC_MAX_SUBSCRIBERS];
    size_t count;
};

static int topic_subscribe(struct topic *t, reading_fn fn, void *ctx)
{
    if (t->count == TOPIC_MAX_SUBSCRIBERS) {
        return -1;
    }
    t->sub[t->count].fn = fn;
    t->sub[t->count].ctx = ctx;
    t->count++;
    return 0;
}

static void topic_publish(const struct topic *t, const struct reading *r)
{
    for (size_t i = 0; i < t->count; i++) {
        t->sub[i].fn(t->sub[i].ctx, r);
    }
}

static void log_reading(void *ctx, const struct reading *r)
{
    (void)ctx;
    printf("log:   reading %u is %d\n", (unsigned)r->seq, r->temperature);
}

static void check_limit(void *ctx, const struct reading *r)
{
    const int16_t *limit = ctx;
    if (r->temperature > *limit) {
        printf("alarm: %d is above %d\n", r->temperature, *limit);
    }
}

static void count_reading(void *ctx, const struct reading *r)
{
    (void)r;
    unsigned *count = ctx;
    (*count)++;
}

int main(void)
{
    static struct topic readings;
    static const int16_t limit = 450;
    unsigned counted = 0;

    (void)topic_subscribe(&readings, log_reading, NULL);
    (void)topic_subscribe(&readings, check_limit, (void *)&limit);
    topic_publish(&readings, &(struct reading){1, 215});
    topic_publish(&readings, &(struct reading){2, 480});

    /* A third consumer: one more subscription, and the publisher does not change. */
    (void)topic_subscribe(&readings, count_reading, &counted);
    topic_publish(&readings, &(struct reading){3, 230});
    printf("counter saw %u reading\n", counted);

    int full = topic_subscribe(&readings, log_reading, NULL);
    printf("a fourth subscription returns %d\n", full);
    return 0;
}
