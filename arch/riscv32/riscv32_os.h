#ifndef _RISCV32_OS_H_
#define _RISCV32_OS_H_

#include <sys/queue.h>

struct task_info;

void ctx_switch(unsigned long **old_sp, unsigned long *new_sp);
void ctx_start(unsigned long **old_sp, unsigned long *new_sp);
void trap_entry(void);
void trap_start(struct task_info *task);

static volatile unsigned long *current_sp = (unsigned long *)0x801ffff0;

static const void *cuurent_sp(void);

#endif