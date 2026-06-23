#ifndef PTHREAD_H
#define PTHREAD_H

#include "sys/queue.h"

struct task_context;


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
    unsigned char * stack;
    unsigned long stack_size;
    void * arg;
    void * retval;
    task_func thread;
    struct task_context_ops ops;
};

struct task_info {
    struct task_context * ctx;
    unsigned int tid;
    TAILQ_ENTRY(task_info) runq_link;
    int status;
};

struct task_info * task_create(task_func thread,void * arg,unsigned long stack_size);
void task_destroy(struct task_info *task);


#endif // PTHREAD_H
