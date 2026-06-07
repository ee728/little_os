#include <string.h>
#include <stdlib.h>
#include "sched.h"
#include "pthread.h"

static unsigned int next_tid = 1;

void thread_stack_init(struct task_info *task, thread_func_t entry, void *arg)
{
	unsigned long *sp = (unsigned long *)((unsigned char *)task + sizeof(struct task_info)
					      + task->stack_size);
	sp -= 34;  /* 136 / sizeof(unsigned long) = 34 */

	memset(sp, 0, 136);

	sp[0] = (unsigned long)entry;    /* offset 0:   ra */
	sp[8] = (unsigned long)arg;      /* offset 32:  a0 */
	sp[30] = (unsigned long)sp;      /* offset 120: sp self */
	sp[29] = (unsigned long)task;    /* offset 116: tp */
	sp[31] = (unsigned long)entry;   /* offset 124: mepc = entry function */
	sp[32] = 0x1880;                 /* offset 128: mstatus (MIE=0, MPIE=1, MPP=11) */

	task->sp = sp;
}

int pthread_create(struct task_info **task_new, unsigned int stack_size,
                   void *arg, thread_func_t entry)
{
	if (!task_new || stack_size < 256)
		return -1;

	unsigned int size = 1;
	while (size < stack_size)
		size <<= 1;

	unsigned int total = sizeof(struct task_info) + size;
	void *raw = malloc(total + size - 1);
	if (!raw)
		return -1;

	struct task_info *task = (struct task_info *)THREAD_ALIGN_UP(raw, size);
	task->mem_base = raw;

	task->tid = next_tid++;
	task->state = THREAD_READY;
	task->priority = SCHED_PRIORITY_DEFAULT;
	task->stack_size = size;
	task->entry = entry;
	task->arg = arg;
	task->retval = NULL;

	thread_stack_init(task, entry, arg);

	if (scheduler)
		scheduler->add_task(task);

	*task_new = task;
	return 0;
}

void pthread_exit(void *retval)
{
	struct task_info *self = current_task();
	if (!self)
		while (1);

	self->state = THREAD_EXITED;
	self->retval = retval;

	schedule();
	while (1);
}