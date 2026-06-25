#include "sched.h"
#include "pthread.h"
#include "stdlib.h"
#include "string.h"
#include "sys/_types.h"
#include "syscall.h"
#include "sys/cdefs.h"
#include "sys/queue.h"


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

void MLFQ_sched_add_task(struct sched_ops *ops ,struct task_info * task)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    if (!task) {
        printf("MLFQ_sched_add_task: task is NULL\n");
        return;
    }
    if(task->priority < 0 || task->priority > 6) {
        printf("MLFQ_sched_add_task: priority out of range\n");
        return;
    }
    if (task->status != THREAD_READY && task->status != THREAD_RUNNING) {
        TAILQ_INSERT_TAIL(&mlfq_ops->sleep_queue, task, runq_link);
    } else {
            TAILQ_INSERT_TAIL(&mlfq_ops->queue[task->priority], task, runq_link);
    }
}

void MLFQ_sched_remove_task(struct sched_ops *ops , struct task_info * task)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    if (!task) {
        printf("MLFQ_sched_remove_task: task is NULL\n");
        return;
    }
    if(task->priority < 0 || task->priority > 6) {
        printf("MLFQ_sched_remove_task: priority out of range\n");
        return;
    }
    if (mlfq_ops->current_task == task) {
        mlfq_ops->current_task = NULL;
    }
    if (task->status == THREAD_READY || task->status == THREAD_RUNNING) {
        TAILQ_REMOVE(&mlfq_ops->queue[task->priority], task, runq_link);
    }else {
        TAILQ_REMOVE(&mlfq_ops->sleep_queue, task, runq_link);
    }

}


void MLFQ_sched_put_current(struct sched_ops *ops)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    struct task_info *cur = mlfq_ops->current_task;
    if (!cur) return;

    if (cur->status == THREAD_READY || cur->status == THREAD_RUNNING)
        TAILQ_INSERT_TAIL(&mlfq_ops->queue[cur->priority], cur, runq_link);
    else if(cur->status == THREAD_SLEEPING)
        TAILQ_INSERT_TAIL(&mlfq_ops->sleep_queue, cur, runq_link);

    mlfq_ops->current_task = NULL;
}

struct task_info * MLFQ_sched_pick_next(struct sched_ops *ops)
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

struct task_info * MLFQ_sched_get_current_task(struct sched_ops *ops)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    return mlfq_ops->current_task;
}

void MLFQ_sched_suspend_task(struct sched_ops *ops, struct task_info *task)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
}

/*把所有符合条件的任务都唤醒放到它们的就绪队列中去 */
void MLFQ_sched_wake_up_task(struct sched_ops *ops)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    unsigned long long mtimes = mlfq_ops->ops.cpu_time;
    struct task_info *task = NULL , * tmp;
    TAILQ_FOREACH_SAFE(task,&mlfq_ops->sleep_queue,runq_link,tmp){
        // printf("%s: wakeup tick = %d, mtimes = %d\n", __func__, task->wakeup_tick, mlfq_ops->ops.cpu_time);
        if (task->wakeup_tick <= mtimes) {
            task->status = THREAD_READY;
            TAILQ_REMOVE(&mlfq_ops->sleep_queue, task, runq_link);
            TAILQ_INSERT_HEAD(&mlfq_ops->queue[task->priority], task, runq_link);
        }
    }
}

void MLFQ_sched_sleep_current(struct sched_ops *ops, unsigned long long ticks)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    unsigned long long mtimes = 0;
    struct task_info * task = NULL;
    task = mlfq_ops->ops.get_current_task(&mlfq_ops->ops);
    mtimes =  mlfq_ops->ops.cpu_time;
    task->wakeup_tick = mtimes+ticks;
    task->status = THREAD_SLEEPING;
}


struct MLFQ_sched_ops MLFQ_sched_ops = {
    .ops = {
        .init = MLFQ_sched_init,
        .add_task = MLFQ_sched_add_task,
        .remove_task = MLFQ_sched_remove_task,
        .get_current_task = MLFQ_sched_get_current_task,
        .put_current = MLFQ_sched_put_current,
        .pick_next = MLFQ_sched_pick_next,
        .suspend_task = MLFQ_sched_suspend_task,
        .wake_up_task = MLFQ_sched_wake_up_task,
        .sleep_task = MLFQ_sched_sleep_current,
    },
};
