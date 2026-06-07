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
		scheduler = &fifo_ops;  /* RR uses same 8-level queue for now */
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

	if (algo == SCHED_ALGO_RR) {
		/* Initialize CLINT timer */
		timer_init();

		/* Set mtvec to trap_entry */
		__asm__ volatile("la t0, trap_entry\n\tcsrw mtvec, t0");

		/* Enable machine timer interrupt (MTIE, bit 7 in mie) */
		unsigned long mie_val;
		__asm__ volatile("csrr %0, mie" : "=r"(mie_val));
		mie_val |= (1 << 7);
		__asm__ volatile("csrw mie, %0" :: "r"(mie_val));

		/* NOTE: mstatus.MIE is NOT enabled here.
		 * The first thread's mret (via trap_start) will enable it. */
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
		if (prev == NULL) {
			/* First thread start via mret-based trap_start */
			__asm__ volatile("mv tp, %0" :: "r"(res.next));
			trap_start(res.next);
			/* never reaches here */
		} else if (scheduler == &fifo_ops) {
			/* Cooperative context switch */
			ctx_switch(&prev->sp, res.next->sp);
		} else {
			/* sched_yield in RR mode should not call schedule() directly.
			 * If we reach here, spin-wait for timer tick. */
			while (1) __asm__ volatile("wfi");
		}
	}
}

void sched_yield(void)
{
	struct task_info *self = current_task();
	if (self && self->state == THREAD_RUNNING) {
		self->state = THREAD_READY;
		scheduler->add_task(self);
	}

	if (scheduler == &fifo_ops) {
		schedule();
	} else {
		/* RR mode: wait for the next timer tick to reschedule */
		__asm__ volatile("wfi");
	}
}