#include <stdlib.h>
#include "riscv32_os.h"
#include "sched.h"

const struct sched_ops *scheduler = NULL;

static void *idle_thread_fn(void *arg)
{
	while (1)
		__asm__ volatile("wfi");
}

void sched_init(enum sched_algorithm algo)
{
	struct task_info *idle_task;
	void *raw;

	switch (algo) {
	case SCHED_ALGO_FIFO:
		scheduler = &fifo_ops;
		break;
	case SCHED_ALGO_RR:
		/* TODO: implement RR scheduler */
		scheduler = &fifo_ops;  /* fallback to FIFO as default */
		break;
	}
	scheduler->init();

	/* Create idle thread (lowest priority, never exits) */
	raw = malloc(sizeof(struct task_info) + 1024 + 1023);
	if (raw) {
		idle_task = (struct task_info *)THREAD_ALIGN_UP(raw, 1024);
		idle_task->mem_base = raw;
		idle_task->tid = 0;
		idle_task->state = THREAD_READY;
		idle_task->priority = SCHED_PRIORITY_MIN;
		idle_task->stack_size = 1024;
		idle_task->entry = idle_thread_fn;
		idle_task->arg = NULL;
		idle_task->retval = NULL;
		thread_stack_init(idle_task, idle_thread_fn, NULL);
		scheduler->add_task(idle_task);
	}
}

void schedule(void)
{
	struct task_info *prev = current_task();
	struct schedule_result res = scheduler->schedule(prev);

	if (!res.next) {
		while (1);
	}

	if (res.next != prev) {
		if (prev) {
			ctx_switch(&prev->sp, res.next->sp);
		} else {
			unsigned long *dummy = 0;
			ctx_switch(&dummy, res.next->sp);
		}
	}
}

void sched_yield(void)
{
	struct task_info *self = current_task();
	if (self && self->state == THREAD_RUNNING)
		self->state = THREAD_READY;
	schedule();
}
