#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "pthread.h"
#include "riscv32_os.h"
#include "sys/queue.h"
#include "sched.h"

struct task_info *task_create(task_func thread, unsigned int priority,
			      void *arg, unsigned long stack_size)
{
	struct task_info *task = malloc(sizeof(struct task_info));
	if (!task)
		return NULL;
	struct task_context *ctx = malloc(sizeof(struct task_context));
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
	task->wakeup_tick = 0;
	task->condition = false;

	MLFQ_sched_ops.ops.add_task(&MLFQ_sched_ops.ops, task);
	return task;
}

void task_destroy(struct task_info *task)
{
	task->ctx->ops->destroy(task->ctx);
	free(task->ctx);
	free(task);
}

void task_exit_trampolin()
{
	struct task_info *current_task = NULL;
	riscv32_disable_irq();
	MLFQ_sched_ops.ops.exit_current(&MLFQ_sched_ops.ops);
	riscv32_enable_irq();
	riscv32_yield();
}

void task_sleep(unsigned long long ticks)
{
	riscv32_disable_irq();
	MLFQ_sched_ops.ops.sleep_task(&MLFQ_sched_ops.ops, ticks);
	riscv32_enable_irq();
	riscv32_yield();
}

void task_suspend(void)
{
	riscv32_disable_irq();
	MLFQ_sched_ops.ops.suspend_current(&MLFQ_sched_ops.ops);
	riscv32_enable_irq();
	riscv32_yield();
}

void task_resume(struct task_info *task)
{
	if (!task)
		return;
	riscv32_disable_irq();
	MLFQ_sched_ops.ops.resume_task(&MLFQ_sched_ops.ops, task);
	riscv32_enable_irq();
	riscv32_yield();
}
