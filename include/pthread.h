#ifndef PTHREAD_H
#define PTHREAD_H

#include <stdbool.h>
#include "sys/_intsup.h"
#include "sys/_types.h"
#include "sys/queue.h"

struct task_context;

enum thread_state {
	THREAD_READY,
	THREAD_RUNNING,
	THREAD_BLOCKED,
	THREAD_SLEEPING,
	THREAD_SUSPENDED,
	THREAD_EXITED,
};


typedef void * (*task_func)(void *arg);
typedef void (*context_save)(struct task_context *ctx);
typedef void (*context_restore)(struct task_context *ctx);
typedef void (*context_init)(struct task_context *ctx, task_func thread, void *arg ,  unsigned long stack_size);
typedef void (*context_destroy)(struct task_context *ctx);

struct task_context_ops {
    context_save save;
    context_restore restore;
    context_init init;
    context_destroy destroy;
};

struct task_context {
    unsigned long * sp;
    unsigned char * stack;
    unsigned long stack_size;
    void * arg;
    void * retval;
    task_func thread;
    void * arch_data;
    struct task_context_ops * ops;
};

struct task_info {
    struct task_context * ctx;
    unsigned int tid;
    enum thread_state status;
    unsigned int priority;
    unsigned long long tick;
    unsigned long long wakeup_tick;
    bool condition;
    TAILQ_ENTRY(task_info) runq_link;
};

struct task_info * task_create(task_func thread,unsigned int priority,void * arg,unsigned long stack_size);
void task_destroy(struct task_info * task);
int task_wakeup(struct task_info * task);
int task_resume(struct task_info * task);

void task_sleep(unsigned long long ticks);

#endif // PTHREAD_H
