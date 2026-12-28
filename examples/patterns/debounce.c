/* Debounce by counting: the reported level changes only after DEBOUNCE_COUNT samples in a row
   differ from it. On a target, call debounce_sample() from a periodic tick. */
#include <stdbool.h>
#include <stdio.h>

#define SAMPLE_MS      5u
#define DEBOUNCE_COUNT 4u /* 4 samples of 5 ms: a level must hold for 20 ms */

struct debounce {
    bool level;     /* the level that the application sees */
    unsigned count; /* samples in a row that differ from it */
};

/* Takes one sample. Returns true when the reported level changes. */
static bool debounce_sample(struct debounce *d, bool raw)
{
    if (raw == d->level) {
        d->count = 0;
        return false;
    }
    if (++d->count < DEBOUNCE_COUNT) {
        return false;
    }
    d->level = raw;
    d->count = 0;
    return true;
}

int main(void)
{
    /* One character for each sample: a press that bounces, a 5 ms dropout, a release. */
    static const char input[] = "0010110111111111011111110010000000";
    struct debounce button = {false, 0};
    bool previous = false;
    unsigned edges = 0, changes = 0;

    for (unsigned i = 0; input[i] != '\0'; i++) {
        bool raw = input[i] == '1';
        edges += raw != previous;
        previous = raw;
        if (debounce_sample(&button, raw)) {
            changes++;
            printf("%3u ms %s\n", i * SAMPLE_MS, button.level ? "pressed" : "released");
        }
    }
    printf("input changed %u times, reported %u times\n", edges, changes);
    return 0;
}
