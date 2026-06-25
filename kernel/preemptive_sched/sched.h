#ifndef SCHED_H
#define SCHED_H

#include "pthread.h"
#include "sys/_types.h"


struct sched_ops {
    void (*init)(struct sched_ops *);
    void (*add_task)(struct sched_ops *, struct task_info *);
    void (*remove_task)(struct sched_ops *, struct task_info *);
    void (*sleep_task)(struct sched_ops *, unsigned long long ticks);
    void (*wake_up_task)(struct sched_ops *);   /*wakeup是不需要主动调用的，条件满足时自动唤醒 */
    void (*suspend_task)(struct sched_ops *, struct task_info *);
    void (*schedule_task)(struct sched_ops *, struct task_info *);  /*主动触发一次调度*/
    struct task_info * (*get_current_task)(struct sched_ops *);
    void (*put_current)(struct sched_ops *);
    struct task_info * (*pick_next)(struct sched_ops *);
    unsigned long long cpu_time;
};

struct MLFQ_sched_ops {
    struct sched_ops ops;
    struct task_info *  current_task;
    /*7条队列，每条队列对应的优先级不同 */
    TAILQ_HEAD(ready, task_info) queue[7];
    TAILQ_HEAD(sleep, task_info) sleep_queue;
    TAILQ_HEAD(suspend, task_info) suspend_queue;
    TAILQ_HEAD(block, task_info) block_queue;
    TAILQ_HEAD(exit, task_info) exit_queue;
};


extern struct MLFQ_sched_ops MLFQ_sched_ops;


#endif
