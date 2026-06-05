#include <sys/queue.h>
#include "riscv32_os.h"
#include "sched.h"

/* 8 priority-level run queues */
static TAILQ_HEAD(, task_info) run_queues[SCHED_NUM_PRIORITIES];

static void fifo_init(void)
{
	for (int i = 0; i < SCHED_NUM_PRIORITIES; i++)
		TAILQ_INIT(&run_queues[i]);
}

static void fifo_add_task(struct task_info *task)
{
	int prio = task->priority;
	if (prio < 0) prio = 0;
	if (prio >= SCHED_NUM_PRIORITIES) prio = SCHED_NUM_PRIORITIES - 1;
	TAILQ_INSERT_TAIL(&run_queues[prio], task, runq_link);
}

static struct schedule_result fifo_schedule(struct task_info *prev)
{
	struct schedule_result res = { NULL };

	/* Re-enqueue prev if it's still runnable */
	if (prev && prev->state == THREAD_READY)
		fifo_add_task(prev);

	/* Walk from highest to lowest priority, pick the first task */
	for (int i = 0; i < SCHED_NUM_PRIORITIES; i++) {
		struct task_info *next = TAILQ_FIRST(&run_queues[i]);
		if (next) {
			TAILQ_REMOVE(&run_queues[i], next, runq_link);
			next->state = THREAD_RUNNING;
			res.next = next;
			break;
		}
	}

	return res;
}

static void fifo_tick(void) { /* FIFO does not use preemption ticks */ }

const struct sched_ops fifo_ops = {
	.init      = fifo_init,
	.add_task  = fifo_add_task,
	.schedule  = fifo_schedule,
	.tick      = fifo_tick,
};

const struct sched_ops *scheduler = NULL;

void sched_init(void)
{
	scheduler = &fifo_ops;
	scheduler->init();
}

void schedule(void)
{
	struct task_info *prev = current_task();
	struct schedule_result res = scheduler->schedule(prev);

	if (!res.next) {
		/* Nothing to run — could enable WFI here */
		while (1);
	}

	if (res.next != prev) {
		if (prev) {
			ctx_switch(&prev->sp, res.next->sp);
		} else {
			/* Boot path: no previous task, save sp to scratch */
			unsigned long *dummy = 0;
			ctx_switch(&dummy, res.next->sp);
		}
	}
}

void sched_yield(void)
{
	schedule();
}
