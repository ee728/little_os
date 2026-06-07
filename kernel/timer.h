#ifndef _TIMER_H_
#define _TIMER_H_

void timer_init(void);
struct task_info *trap_handler_c(struct task_info *current);

#endif