#include "FreeRTOS.h"
#include "task.h"

#include "rt.h"

/* One task that prints a line and then reads the high water mark of its own stack. The print is the deepest
   chain of calls that the task makes, so the mark is taken after the deepest use, which is what
   tools/stack_depth.py computes from the call graph. */

static void worker_task(void *arg)
{
    (void)arg;
    rt_say("worker: first line, the deepest call chain of the task");
    rt_say_u32("worker: stack words that were never used", (uint32_t)uxTaskGetStackHighWaterMark(NULL));
    rt_finish(0);
}

int main(void)
{
    (void)xTaskCreate(worker_task, "worker", 128, NULL, 1, NULL);
    vTaskStartScheduler();
    for (;;) {
    }
}
