#include "riscv32_os.h"
#include "sys/_types.h"
#include "sys/cdefs.h"

#define TICK_INTERVAL 500000

void printf(const char *fmt, ...);

static void set_next_mtimecmp(void)
{
	volatile unsigned long *mtimecmp_lo = (volatile unsigned long *)CLINT_MTIMECMP;
	volatile unsigned long *mtimecmp_hi = (volatile unsigned long *)(CLINT_MTIMECMP + 4);
	volatile unsigned long *mtime_lo    = (volatile unsigned long *)CLINT_MTIME;
	volatile unsigned long *mtime_hi    = (volatile unsigned long *)(CLINT_MTIME + 4);

	unsigned long now_lo = *mtime_lo;
	unsigned long now_hi = *mtime_hi;
	unsigned long long now = ((unsigned long long)now_hi << 32) | now_lo;
	unsigned long long next = now + TICK_INTERVAL;

	*mtimecmp_hi = (unsigned long)(next >> 32);
	*mtimecmp_lo = (unsigned long)next;
}

void trap_handler(void)
{
		// printf("timer!\n");
		set_next_mtimecmp();
}

/*
 * mcause:中断触发原因
 * arg2:
 * return: 返回下一个任务的栈顶指针
 */
unsigned long * os_schedule_handler(int mcause)
{
    return NULL;
}
