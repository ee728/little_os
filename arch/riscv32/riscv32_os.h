#ifndef _RISCV32_OS_H_
#define _RISCV32_OS_H_

#include <sys/queue.h>

struct task_info;

/* --- 上下文切换（汇编实现，在 trap.s / riscv32_startup.s） --- */
void ctx_switch(unsigned long **old_sp, unsigned long *new_sp);
void ctx_start(unsigned long **old_sp, unsigned long *new_sp);
void trap_start(struct task_info *task);
extern void trap_entry(void);

/* --- 中断控制（汇编实现，在 trap.s） --- */
unsigned long intr_disable(void);
void intr_enable(void);
void intr_restore(unsigned long flags);
void wait_for_interrupt(void);

/* --- CSR 访问（inline 包装） --- */
static inline unsigned long read_csr_mcause(void)
{
    unsigned long val;
    __asm__ volatile("csrr %0, mcause" : "=r"(val));
    return val;
}

static inline unsigned long read_csr_mepc(void)
{
    unsigned long val;
    __asm__ volatile("csrr %0, mepc" : "=r"(val));
    return val;
}

static inline void write_csr_mtvec(unsigned long addr)
{
    __asm__ volatile("csrw mtvec, %0" :: "r"(addr));
}

static inline unsigned long read_csr_mie(void)
{
    unsigned long val;
    __asm__ volatile("csrr %0, mie" : "=r"(val));
    return val;
}

static inline void write_csr_mie(unsigned long val)
{
    __asm__ volatile("csrw mie, %0" :: "r"(val));
}

/* tp 寄存器 = 当前线程的 task_info 指针 */
static inline void *read_tp(void)
{
    void *ptr;
    __asm__ volatile("mv %0, tp" : "=r"(ptr));
    return ptr;
}

static inline void write_tp(const void *ptr)
{
    __asm__ volatile("mv tp, %0" :: "r"(ptr));
}

/* 启动时 SP 记录区（写入 riscv32_startup.s，读取在 my_os.c） */
static volatile unsigned long *current_sp = (unsigned long *)0x801ffff0;

#endif