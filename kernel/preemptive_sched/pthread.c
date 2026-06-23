#include <stdlib.h>
#include <string.h>
#include "pthread.h"
#include "sys/_types.h"
#include "riscv32_os.h"

struct task_info * task_create(task_func thread,void * arg,unsigned long stack_size)
{
    struct task_info * task = malloc(sizeof(struct task_info));
    if (!task)
        return NULL;
    struct task_context * ctx = malloc(sizeof(struct task_context));

    if (!ctx) {
        free(task);
        return NULL;
    }

    memcpy(&ctx->ops, &riscv32_ops, sizeof(riscv32_ops));
    task->ctx = ctx;
    task->ctx->ops.init(task->ctx, thread, arg, stack_size);

    return task;
}

void task_destroy(struct task_info * task)
{
    task->ctx->ops.destroy(task->ctx);
    free(task->ctx);
    free(task);
}
