#ifndef _SCHED_H_
#define _SCHED_H_

#include "pthread.h"

#define SCHED_FIFO  1
#define SCHED_RR    2

enum sched_algorithm {
	SCHED_ALGO_FIFO,
	SCHED_ALGO_RR,
};

struct schedule_result {
	struct task_info *next;
};

struct sched_ops {
	void (*init)(void);
	void (*add_task)(struct task_info *task);
	struct schedule_result (*schedule)(struct task_info *prev);
	void (*tick)(void);
};

extern const struct sched_ops *scheduler;

void sched_init(enum sched_algorithm algo);
void schedule(void);
void sched_yield(void);

extern const struct sched_ops fifo_ops;
extern const struct sched_ops rr_ops;

#endif