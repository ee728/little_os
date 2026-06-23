#ifndef SCHED_H
#define SCHED_H

#include "pthread.h"

typedef struct task_info * (*sched_next)();

struct sched_ops {
    void (*init)(struct sched_ops *);
    void (*add_task)(struct sched_ops *, struct task_info *);
    void (*remove_task)(struct sched_ops *, struct task_info *);
    void (*wake_up_task)(struct sched_ops *, struct task_info *);
    struct task_info * (*get_next_task)(struct sched_ops *);
    struct task_info * (*get_current_task)(struct sched_ops *);
};

struct MLFQ_sched_ops {
    struct sched_ops ops;
    struct task_info *  current_task;
    /*7条队列，每条队列对应的优先级不同 */
    TAILQ_HEAD(ready, task_info) queue[7];
    TAILQ_HEAD(sleep, task_info) sleep_queue;
};


extern struct MLFQ_sched_ops MLFQ_sched_ops;


#endif
