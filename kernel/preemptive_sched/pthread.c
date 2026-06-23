#include <stdlib.h>
#include <string.h>
#include "pthread.h"
#include "sys/_types.h"
#include "riscv32_os.h"
#include "sys/queue.h"
#include "sched.h"


struct task_info * task_create(task_func thread,unsigned int priority,void * arg,unsigned long stack_size)
{
    struct task_info * task = malloc(sizeof(struct task_info));
    if (!task)
        return NULL;
    struct task_context * ctx = malloc(sizeof(struct task_context));
    if (!ctx) {
        free(task);
        return NULL;
    }
    task->tick = 0;
    task->priority = priority;
    task->status = THREAD_READY;

    /*后续这一块需要修改，使用编译时指定架构来确定是使用哪个结构体 */
    ctx->ops = &riscv32_ops;
    task->ctx = ctx;
    task->ctx->ops->init(task->ctx, thread, arg, stack_size);

    MLFQ_sched_ops.ops.add_task(&MLFQ_sched_ops.ops, task);
    return task;
}

void task_destroy(struct task_info * task)
{
    task->ctx->ops->destroy(task->ctx);
    free(task->ctx);
    free(task);
}
