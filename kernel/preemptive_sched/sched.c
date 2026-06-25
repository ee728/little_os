#include "sched.h"
#include "pthread.h"
#include "stdlib.h"
#include "string.h"
#include "sys/_types.h"
#include "syscall.h"
#include "sys/cdefs.h"
#include "sys/queue.h"

/*基本上所有的函数都需要在原子上下文执行 */

void MLFQ_sched_init(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	mlfq_ops->current_task = NULL;
	for (int i = 0; i < 7; i++) {
		TAILQ_INIT(&mlfq_ops->queue[i]);
	}
	TAILQ_INIT(&mlfq_ops->sleep_queue);
	TAILQ_INIT(&mlfq_ops->block_queue);
	TAILQ_INIT(&mlfq_ops->suspend_queue);
	TAILQ_INIT(&mlfq_ops->exit_queue);
}

void MLFQ_sched_add_task(struct sched_ops *ops, struct task_info *task)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	if (!task) {
		printf("MLFQ_sched_add_task: task is NULL\n");
		return;
	}
	if (task->priority < 0 || task->priority > 6) {
		printf("MLFQ_sched_add_task: priority out of range\n");
		return;
	}
	if (task->status != THREAD_READY && task->status != THREAD_RUNNING) {
		TAILQ_INSERT_TAIL(&mlfq_ops->sleep_queue, task, runq_link);
	} else {
		TAILQ_INSERT_TAIL(&mlfq_ops->queue[task->priority], task,
				  runq_link);
	}
}

void MLFQ_sched_put_current(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	struct task_info *cur = mlfq_ops->current_task;
	if (!cur)
		return;

	if (cur->status == THREAD_READY || cur->status == THREAD_RUNNING)
		TAILQ_INSERT_TAIL(&mlfq_ops->queue[cur->priority], cur,
				  runq_link);
	else if (cur->status == THREAD_SLEEPING)
		TAILQ_INSERT_TAIL(&mlfq_ops->sleep_queue, cur, runq_link);
	else if (cur->status == THREAD_EXITED)
		TAILQ_INSERT_TAIL(&mlfq_ops->exit_queue, cur, runq_link);
	else if (cur->status == THREAD_SUSPENDED)
		TAILQ_INSERT_TAIL(&mlfq_ops->suspend_queue, cur, runq_link);
	mlfq_ops->current_task = NULL;
}

struct task_info *MLFQ_sched_pick_next(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	for (int i = 0; i < 7; i++) {
		struct task_info *next = TAILQ_FIRST(&mlfq_ops->queue[i]);
		if (next) {
			TAILQ_REMOVE(&mlfq_ops->queue[i], next, runq_link);
			mlfq_ops->current_task = next;
			return next;
		}
	}
	return NULL;
}

struct task_info *MLFQ_sched_get_current_task(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	return mlfq_ops->current_task;
}

void MLFQ_sched_suspend_current(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	struct task_info *task = mlfq_ops->ops.get_current_task(&mlfq_ops->ops);
	task->status = THREAD_SUSPENDED;

}

/*唯一一个用户空间会调用的直接操作队列的函数，正常情况都是由put current部分进行操作 */
void MLFQ_sched_resume_task(struct sched_ops *ops, struct task_info *task)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	if (!task) {
		printf("MLFQ_sched_resume_task: task is NULL\n");
		return;
	}
	if (task->status != THREAD_SUSPENDED) {
		printf("error : task is not suspended,its a mistake\n");
		return;
	}
	TAILQ_REMOVE(&mlfq_ops->suspend_queue, task, runq_link);
	task->status = THREAD_READY;
	TAILQ_INSERT_HEAD(&mlfq_ops->queue[task->priority], task, runq_link);
}

void MLFQ_sched_wake_up_task(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	unsigned long long mtimes = mlfq_ops->ops.cpu_time;
	struct task_info *task = NULL, *tmp;
	TAILQ_FOREACH_SAFE(task, &mlfq_ops->sleep_queue, runq_link, tmp)
	{
		if (task->wakeup_tick <= mtimes) {
			task->status = THREAD_READY;
			TAILQ_REMOVE(&mlfq_ops->sleep_queue, task, runq_link);
			TAILQ_INSERT_HEAD(&mlfq_ops->queue[task->priority],
					  task, runq_link);
		}
	}
}

void MLFQ_sched_sleep_current(struct sched_ops *ops, unsigned long long ticks)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	unsigned long long mtimes = 0;
	struct task_info *task = NULL;
	task = mlfq_ops->ops.get_current_task(&mlfq_ops->ops);
	mtimes = mlfq_ops->ops.cpu_time;
	task->wakeup_tick = mtimes + ticks;
	task->status = THREAD_SLEEPING;
}

void MLFQ_sched_exit_current(struct sched_ops *ops)
{
	struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
	struct task_info *task = NULL;
	task = mlfq_ops->ops.get_current_task(&mlfq_ops->ops);
	task->status = THREAD_EXITED;
}

struct MLFQ_sched_ops MLFQ_sched_ops = {
    .ops = {
        .init = MLFQ_sched_init,
        .add_task = MLFQ_sched_add_task,
        .get_current_task = MLFQ_sched_get_current_task,
        .put_current = MLFQ_sched_put_current,
        .pick_next = MLFQ_sched_pick_next,
        .suspend_current = MLFQ_sched_suspend_current,
        .resume_task = MLFQ_sched_resume_task,
        .wake_up_task = MLFQ_sched_wake_up_task,
        .sleep_task = MLFQ_sched_sleep_current,
        .exit_current = MLFQ_sched_exit_current,
    },
};
