#ifndef _RISCV32_OS_H_
#define _RISCV32_OS_H_

#include <sys/queue.h>
#include "pthread.h"
#include "syscall.h"

#define MTIE 0x80   // bit 7
#define MIE  0x8    // bit 3


#define REG_WRITE_HI(addr, val) *(volatile unsigned long *)(addr + 4) = (val)
#define REG_WRITE_LO(addr, val) *(volatile unsigned long *)(addr) = (val)

#define REG_READ_HI(addr) *(volatile unsigned long *)(addr + 4)
#define REG_READ_LO(addr) *(volatile unsigned long *)(addr)

extern struct task_context_ops riscv32_ops;

unsigned long long riscv32_get_mtime(void);
void riscv32_set_next_mtimecmp(void);
void riscv32_timer_init(void * handler_func);
void *trap_handler(void *save_frame);

#endif

// comment placeholder to read the file
