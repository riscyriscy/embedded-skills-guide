/* A log of sensor readings that keeps every one of them on the heap, to give a heap profiler
   something to find. With -DBOUNDED it keeps only the latest 64 readings. */
#define _POSIX_C_SOURCE 200809L /* strdup */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t time_ms;
    int16_t value;
    char *text; /* the line that was printed for this reading */
} record_t;

static record_t *records;
static size_t count;
static size_t capacity;

static void store(uint32_t time_ms, int16_t value)
{
#ifdef BOUNDED
    if (count == 64) {
        free(records[0].text);
        memmove(&records[0], &records[1], 63 * sizeof records[0]);
        count--;
    }
#endif
    if (count == capacity) {
        capacity = capacity == 0 ? 64 : capacity * 2;
        record_t *more = realloc(records, capacity * sizeof records[0]);
        if (more == NULL) {
            exit(1);
        }
        records = more;
    }
    char line[48];
    snprintf(line, sizeof line, "t=%u ms value=%d", (unsigned)time_ms, value);
    records[count++] = (record_t){time_ms, value, strdup(line)};
}

int main(void)
{
    for (int i = 0; i < 2000; i++) {
        store((uint32_t)i * 10, (int16_t)(i % 1000));
    }
    int32_t sum = 0;
    for (size_t i = 0; i < count; i++) {
        sum += records[i].value;
        free(records[i].text);
    }
    printf("readings kept: %zu, sum of values: %d\n", count, (int)sum);
    free(records);
    return 0;
}
