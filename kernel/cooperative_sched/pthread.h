#ifndef _PTHREAD_H_
#define _PTHREAD_H_

#include <sys/queue.h>

/* Priority: 0 (highest) ~ 7 (lowest) */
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

/* Align a value up to the nearest power-of-2 boundary */
#define THREAD_ALIGN_UP(val, align) \
	(((unsigned long)(val) + (align) - 1) & ~((unsigned long)(align) - 1))

/* Given a stack pointer, find the task_info at the aligned base */
#define THREAD_FROM_SP(sp, stack_size) \
	((struct task_info *)((unsigned long)(sp) & ~((unsigned long)(stack_size) - 1)))

struct task_info {
	unsigned long *sp;                      /* saved stack pointer */
	unsigned int tid;                       /* thread ID */
	enum thread_state state;                /* thread state */
	int priority;                           /* 0 (highest) ~ 7 (lowest) */
	unsigned int stack_size;                /* stack size (power of 2) */
	thread_func_t entry;                    /* thread entry function */
	void *arg;                              /* argument to entry */
	void *retval;                           /* exit return value */
	void *mem_base;                         /* raw malloc pointer for free */
	TAILQ_ENTRY(task_info) runq_link;       /* run queue link */
};

/* Initialize a thread's stack frame before first run */
void thread_stack_init(struct task_info *task, thread_func_t entry, void *arg);

/* Get the current running task from the fixed __current_sp location.
 * During boot (no thread running), returns NULL. */
static inline struct task_info *current_task(void)
{
	struct task_info *task;
	__asm__ volatile("mv %0, tp" : "=r"(task));
	return task;
}

/* Terminate the calling thread */
void pthread_exit(void *retval) __attribute__((noreturn));

/* Create a new thread */
int pthread_create(struct task_info **task_new, unsigned int stack_size,
                   void *arg, thread_func_t entry);

#endif /* _PTHREAD_H_ */
