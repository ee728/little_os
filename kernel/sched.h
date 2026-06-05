#ifndef _SCHED_H_
#define _SCHED_H_

#include "pthread.h"

#define SCHED_FIFO  1
#define SCHED_RR    2

/* Supported scheduling algorithms */
enum sched_algorithm {
	SCHED_ALGO_FIFO,
	SCHED_ALGO_RR,
};

/* The return value from a scheduler's pick operation */
struct schedule_result {
	struct task_info *next;  /* NULL if no task available */
};

/* Scheduler operations — implementation is hidden behind this interface */
struct sched_ops {
	void (*init)(void);
	void (*add_task)(struct task_info *task);
	struct schedule_result (*schedule)(struct task_info *prev);
	void (*tick)(void);
};

/* Current active scheduler */
extern const struct sched_ops *scheduler;

/* Initialize the scheduler (call once at boot) */
void sched_init(enum sched_algorithm algo);

/* Main scheduling entry: calls scheduler->schedule(), then ctx_switch */
void schedule(void);

/* Voluntarily yield the CPU */
void sched_yield(void);

/* Algorithm-specific ops, defined in their respective source files */
extern const struct sched_ops fifo_ops;

#endif /* _SCHED_H_ */
