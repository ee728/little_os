#include <string.h>
#include <stdlib.h>
#include "sched.h"
#include "pthread.h"

static unsigned int next_tid = 1;

void thread_stack_init(struct task_info *task, thread_func_t entry, void *arg)
{
	/* SP points to the top of the stack, then offset by 128 bytes for the save frame */
	unsigned long *sp = (unsigned long *)((unsigned char *)task + sizeof(struct task_info)
					      + task->stack_size);
	sp -= 32;  /* 128 / sizeof(unsigned long) = 32 */

	/* Zero the save frame */
	memset(sp, 0, 128);

	/* Set ra = entry function, a0 = argument */
	sp[0] = (unsigned long)entry;   /* offset 0: ra */
	sp[8] = (unsigned long)arg;     /* offset 32: a0 */

	/* Set sp restore value (offset 120) so final sp lands at stack top */
	sp[30] = (unsigned long)sp;     /* after RESTORE + addi sp,sp,128 → sp = stack_top */
	sp[29] = (unsigned long)task;	/* offset 116: tp */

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

	/* Add to the active scheduler */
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

	/* TODO: defer free after ctx_switch (reaper / idle thread) */

	schedule();
	while (1);  /* not reached */
}
