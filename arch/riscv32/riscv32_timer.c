#include "riscv32_os.h"
#include "sys/_intsup.h"
#include "sys/_types.h"
#include "sys/cdefs.h"
#include <stdio.h>
#include <string.h>
#include "sched.h"


#define TICK_INTERVAL 500000

#define CLINT_BASE      0x02000000UL
#define CLINT_MTIMECMP  (CLINT_BASE + 0x4000)
#define CLINT_MTIME     (CLINT_BASE + 0xbff8)

extern struct task_info *task;
extern struct task_info *task2;

unsigned long long riscv32_get_mtime(void)
{
    unsigned long long now;
    unsigned long now_lo, now_hi;
    do {
        now_lo = REG_READ_LO(CLINT_MTIME);
        now_hi = REG_READ_HI(CLINT_MTIME);
        now = ((unsigned long long)now_hi << 32) | now_lo;
    }while (now_hi != REG_READ_HI(CLINT_MTIME));
	return now;
}

void riscv32_set_next_mtimecmp(void)
{
	unsigned long now_lo = REG_READ_LO(CLINT_MTIME);
	unsigned long now_hi = REG_READ_HI(CLINT_MTIME);
	unsigned long long now = riscv32_get_mtime();
	unsigned long long next = now + TICK_INTERVAL;

	REG_WRITE_HI(CLINT_MTIMECMP, (unsigned long)(next >> 32));
	REG_WRITE_LO(CLINT_MTIMECMP, (unsigned long)next);
}

/* Initialize the timer — mtvec points to __trap_vector */
void riscv32_timer_init(void * handler_func)
{
    (void)handler_func;
    extern char __trap_vector;
    if(handler_func == NULL)
        asm("csrw mtvec, %0" : : "r"(&__trap_vector));
    else
        asm("csrw mtvec, %0" : : "r"(handler_func));
    riscv32_set_next_mtimecmp();
    asm("csrs mie, %0" : : "r"(0x880));
    asm("csrs mstatus, %0" : : "r"(0x8));
}

static struct task_info *current = NULL;

void *trap_handler(void *save_frame)
{
    riscv32_set_next_mtimecmp();
    if (!current) {
        /* First tick: switch from main to test task */
        current = MLFQ_sched_ops.ops.get_current_task(&MLFQ_sched_ops.ops);
        return current->ctx->sp;
    }

    /* Save current sp to current task's ctx */
    current->ctx->sp = (unsigned long *)save_frame;
    current = MLFQ_sched_ops.ops.get_next_task(&MLFQ_sched_ops.ops);

    /* TODO: scheduler picks next task here */
    return current->ctx->sp;
}
