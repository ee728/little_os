#ifndef _WAIT_H_
#define _WAIT_H_

#include "pthread.h"

struct wait_queue {
    TAILQ_HEAD(wq_head, task_info) head;
};

void wq_init(struct wait_queue *wq);
void wq_enqueue(struct wait_queue *wq, struct task_info *task, unsigned long wakeup_mtime);
struct task_info *wq_wakeup_one(struct wait_queue *wq);
void wq_wakeup_all(struct wait_queue *wq);
int wq_timeout_check(struct wait_queue *wq, unsigned long mtime_now);

#endif
