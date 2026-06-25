#include "riscv32_os.h"
#include "sched.h"
#include "sys/_intsup.h"
#include "sys/_types.h"
#include "sys/cdefs.h"
#include <stdio.h>
#include <string.h>

#define TICK_INTERVAL 500000

#define CLINT_BASE 0x02000000UL
#define CLINT_MTIMECMP (CLINT_BASE + 0x4000)
#define CLINT_MTIME (CLINT_BASE + 0xbff8)

unsigned long long riscv32_get_mtime(void)
{
	unsigned long long now;
	unsigned long now_lo, now_hi;
	do {
		now_lo = REG_READ_LO(CLINT_MTIME);
		now_hi = REG_READ_HI(CLINT_MTIME);
		now = ((unsigned long long)now_hi << 32) | now_lo;
	} while (now_hi != REG_READ_HI(CLINT_MTIME));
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

void riscv32_vector_init(void)
{
	extern char __trap_vector;
	asm("csrw mtvec, %0" : : "r"(&__trap_vector));
}

void riscv32_enable_timer_interrupt(void)
{
	riscv32_set_next_mtimecmp();
	asm("csrs mie, %0" : : "r"(MTIE));
}

void riscv32_enable_irq(void)
{
	asm("csrs mstatus, %0" : : "r"(MIE));
}

void riscv32_disable_irq(void)
{
	asm("csrc mstatus, %0" : : "r"(MIE));
}

void riscv32_yield(void)
{
	asm volatile("ecall");
}

/*进入此函数时中断处于关闭状态 */
void *trap_handler(void *save_frame)
{
	unsigned long mcause = 0;
	unsigned long *fp = NULL;
	struct task_info *cur =
		MLFQ_sched_ops.ops.get_current_task(&MLFQ_sched_ops.ops);
	asm volatile("csrr %0, mcause" : "=r"(mcause));
	if (mcause == 11) { /*ecall导致的中断 */
		fp = save_frame;
		fp[31] += 4;
	} else if (mcause == 0x80000007) { /*定时器中断 */
		riscv32_set_next_mtimecmp();
		MLFQ_sched_ops.ops.cpu_time++;
		if (cur)
			cur->tick++;
	} else {
		while (1)
			;
	}
	if (cur)
		cur->ctx->sp = save_frame;
	MLFQ_sched_ops.ops.cpu_time++;
	MLFQ_sched_ops.ops.put_current(&MLFQ_sched_ops.ops);
	MLFQ_sched_ops.ops.wake_up_task(&MLFQ_sched_ops.ops);
	cur = MLFQ_sched_ops.ops.pick_next(&MLFQ_sched_ops.ops);
	return cur ? cur->ctx->sp : save_frame;
}
