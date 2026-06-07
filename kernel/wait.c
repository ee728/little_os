#include "wait.h"
#include "sched.h"

void wq_init(struct wait_queue *wq)
{
    TAILQ_INIT(&wq->head);
}

void wq_enqueue(struct wait_queue *wq, struct task_info *task, unsigned long wakeup_mtime)
{
    task->state = THREAD_BLOCKED;
    task->wakeup_time = wakeup_mtime;
    TAILQ_INSERT_TAIL(&wq->head, task, wait_link);
}

struct task_info *wq_wakeup_one(struct wait_queue *wq)
{
    struct task_info *task = TAILQ_FIRST(&wq->head);
    if (task) {
        TAILQ_REMOVE(&wq->head, task, wait_link);
        task->state = THREAD_READY;
        task->wakeup_time = 0;
        if (scheduler)
            scheduler->add_task(task);
    }
    return task;
}

void wq_wakeup_all(struct wait_queue *wq)
{
    struct task_info *task;
    while ((task = TAILQ_FIRST(&wq->head)) != NULL) {
        TAILQ_REMOVE(&wq->head, task, wait_link);
        task->state = THREAD_READY;
        task->wakeup_time = 0;
        if (scheduler)
            scheduler->add_task(task);
    }
}

int wq_timeout_check(struct wait_queue *wq, unsigned long mtime_now)
{
    struct task_info *task, *tmp;
    int count = 0;

    TAILQ_FOREACH_SAFE(task, &wq->head, wait_link, tmp) {
        if (task->wakeup_time != 0 && mtime_now >= task->wakeup_time) {
            TAILQ_REMOVE(&wq->head, task, wait_link);
            task->state = THREAD_READY;
            task->wakeup_time = 0;
            if (scheduler)
                scheduler->add_task(task);
            count++;
        }
    }
    return count;
}
