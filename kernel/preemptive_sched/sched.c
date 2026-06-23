#include "sched.h"
#include "pthread.h"
#include "stdlib.h"
#include "string.h"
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
}

/*目前的写法只能在还没有开始调度的时候添加任务*/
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
        if (mlfq_ops->current_task == NULL)
            mlfq_ops->current_task = task;
        else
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

struct task_info * MLFQ_get_next_task(struct sched_ops *ops)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    struct task_info * current_task = mlfq_ops->ops.get_current_task(ops);
    struct task_info *next = NULL;
    if ((current_task->status ==THREAD_READY || current_task->status == THREAD_RUNNING) && current_task !=NULL) {
        TAILQ_INSERT_TAIL(&mlfq_ops->queue[current_task->priority], current_task, runq_link);   /*fifo调度，被调度过的任务放到其对应队列的尾部 */
    }else {
        TAILQ_INSERT_TAIL(&mlfq_ops->sleep_queue, current_task, runq_link);
    }
    for (int i = 0; i < 7; i++) {
        next = TAILQ_FIRST(&mlfq_ops->queue[i]);
        if (next)
        {
            TAILQ_REMOVE(&mlfq_ops->queue[i], next, runq_link);
            mlfq_ops->current_task = next;
            break;
        }
    }
    return next;
}

struct task_info * MLFQ_sched_get_current_task(struct sched_ops *ops)
{
    struct MLFQ_sched_ops *mlfq_ops = (struct MLFQ_sched_ops *)ops;
    return mlfq_ops->current_task;
}


struct MLFQ_sched_ops MLFQ_sched_ops = {
    .ops = {
        .init = MLFQ_sched_init,
        .add_task = MLFQ_sched_add_task,
        .remove_task = MLFQ_sched_remove_task,
        .get_next_task = MLFQ_get_next_task,
        .get_current_task = MLFQ_sched_get_current_task,
    },
};
