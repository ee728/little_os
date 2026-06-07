#ifndef _PTHREAD_H_
#define _PTHREAD_H_

#include <sys/queue.h>
#include "riscv32_os.h"

#define SCHED_PRIORITY_MAX       0
#define SCHED_PRIORITY_MIN       7
#define SCHED_PRIORITY_DEFAULT   5
#define SCHED_NUM_PRIORITIES     8

typedef void *(*thread_func_t)(void *);

enum thread_state {
	THREAD_UNUSED,
	THREAD_READY,
	THREAD_RUNNING,
	THREAD_BLOCKED,
	THREAD_SUSPENDED,
	THREAD_EXITED,
};

#define THREAD_ALIGN_UP(val, align) \
	(((unsigned long)(val) + (align) - 1) & ~((unsigned long)(align) - 1))

#define THREAD_FROM_SP(sp, stack_size) \
	((struct task_info *)((unsigned long)(sp) & ~((unsigned long)(stack_size) - 1)))

struct task_info {
	unsigned long *sp;
	unsigned int tid;
	enum thread_state state;
	int priority;
	unsigned int stack_size;
	thread_func_t entry;
	void *arg;
	void *retval;
	void *mem_base;
	TAILQ_ENTRY(task_info) runq_link;
	TAILQ_ENTRY(task_info) wait_link;    /* for wait queues (sleep, blocked) */
	unsigned long wakeup_time;            /* absolute mtime for timeout wakeup, 0 = no timeout */
};

void thread_stack_init(struct task_info *task, thread_func_t entry, void *arg);

static inline struct task_info *current_task(void)
{
	return (struct task_info *)read_tp();
}

void pthread_exit(void *retval) __attribute__((noreturn));

int pthread_create(struct task_info **task_new, unsigned int stack_size,
                   void *arg, thread_func_t entry);

#endif