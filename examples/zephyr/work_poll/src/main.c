#include <zephyr/kernel.h>
#include <zephyr/irq.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/reboot.h>

/* Part 1: an interrupt hands work to a thread three ways, and the time from the
   interrupt to the first instruction of the work is read from the cycle counter.
   Part 2: one thread waits for a semaphore and a message queue at once with k_poll. */

#define DEVICE_IRQ 31
#define RUNS       8

enum { BY_SEMAPHORE, BY_SYSTEM_QUEUE, BY_OWN_QUEUE, WAYS };

K_SEM_DEFINE(wake, 0, 1);
K_SEM_DEFINE(done, 0, 1);
K_THREAD_STACK_DEFINE(own_stack, 1024);
static struct k_work_q own_queue;
static struct k_work system_work, own_work;
static volatile uint32_t stamp, way, spent;

static uint32_t since_stamp(void)
{
	return k_cycle_get_32() - stamp;
}

static void device_isr(const void *arg)
{
	ARG_UNUSED(arg);
	stamp = k_cycle_get_32();
	switch (way) {
	case BY_SEMAPHORE:
		k_sem_give(&wake);
		break;
	case BY_SYSTEM_QUEUE:
		k_work_submit(&system_work);
		break;
	default:
		k_work_submit_to_queue(&own_queue, &own_work);
		break;
	}
}

static void work_handler(struct k_work *work)
{
	ARG_UNUSED(work);
	spent = since_stamp();
	k_sem_give(&done);
}

/* The thread that the semaphore wakes. It is blocked in k_sem_take when the interrupt arrives. */
static void waiter(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	for (;;) {
		(void)k_sem_take(&wake, K_FOREVER);
		spent = since_stamp();
		k_sem_give(&done);
	}
}

K_THREAD_DEFINE(waiter_thread, 1024, waiter, NULL, NULL, NULL, 5, 0, 0);

static void measure(const char *name, uint32_t which)
{
	uint32_t least = 0xFFFFFFFFu, greatest = 0;
	way = which;
	for (int i = 0; i < RUNS; i++) {
		k_msleep(3);
		NVIC_SetPendingIRQ(DEVICE_IRQ);
		(void)k_sem_take(&done, K_FOREVER);
		least = MIN(least, spent);
		greatest = MAX(greatest, spent);
	}
	printk("%-34s least %u, greatest %u cycles\n", name, least, greatest);
}

K_SEM_DEFINE(poll_sem, 0, 1);
K_MSGQ_DEFINE(poll_queue, sizeof(uint32_t), 4, 4);

static void poll_thread(void *a, void *b, void *c)
{
	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	struct k_poll_event events[2] = {
		K_POLL_EVENT_STATIC_INITIALIZER(K_POLL_TYPE_SEM_AVAILABLE,
						K_POLL_MODE_NOTIFY_ONLY, &poll_sem, 0),
		K_POLL_EVENT_STATIC_INITIALIZER(K_POLL_TYPE_MSGQ_DATA_AVAILABLE,
						K_POLL_MODE_NOTIFY_ONLY, &poll_queue, 0),
	};
	for (int round = 0; round < 4; round++) {
		int rc = k_poll(events, 2, K_MSEC(100));
		if (rc != 0) {
			printk("t=%3u ms  k_poll returned %d (timeout)\n", k_uptime_get_32(), rc);
			break;
		}
		if (events[0].state == K_POLL_STATE_SEM_AVAILABLE) {
			(void)k_sem_take(&poll_sem, K_NO_WAIT);
			printk("t=%3u ms  semaphore ready\n", k_uptime_get_32());
		}
		if (events[1].state == K_POLL_STATE_MSGQ_DATA_AVAILABLE) {
			uint32_t item;
			(void)k_msgq_get(&poll_queue, &item, K_NO_WAIT);
			printk("t=%3u ms  queue item %u\n", k_uptime_get_32(), item);
		}
		events[0].state = K_POLL_STATE_NOT_READY;
		events[1].state = K_POLL_STATE_NOT_READY;
	}
	sys_reboot(SYS_REBOOT_COLD);
}

K_THREAD_DEFINE(poller, 1024, poll_thread, NULL, NULL, NULL, 6, 0, 1000);

int main(void)
{
	IRQ_CONNECT(DEVICE_IRQ, 3, device_isr, NULL, 0);
	irq_enable(DEVICE_IRQ);
	k_work_init(&system_work, work_handler);
	k_work_init(&own_work, work_handler);
	k_work_queue_start(&own_queue, own_stack, K_THREAD_STACK_SIZEOF(own_stack), 5,
			   NULL);

	/* Below the three receiving threads, so that each one is blocked and takes over from here. */
	k_thread_priority_set(k_current_get(), 10);
	measure("semaphore and k_sem_take", BY_SEMAPHORE);
	measure("k_work_submit, system work queue", BY_SYSTEM_QUEUE);
	measure("k_work_submit_to_queue, own queue", BY_OWN_QUEUE);
	k_thread_priority_set(k_current_get(), 0);

	k_sleep(K_MSEC(1100 - (int32_t)k_uptime_get_32()));
	uint32_t item = 7;
	k_sem_give(&poll_sem);
	k_msleep(10);
	k_msgq_put(&poll_queue, &item, K_NO_WAIT);
	k_msleep(10);
	k_sem_give(&poll_sem);
	item = 8;
	k_msgq_put(&poll_queue, &item, K_NO_WAIT);
	return 0;
}
