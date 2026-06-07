#include <stdint.h>
#include "pthread.h"
#include "sched.h"
#include "timer.h"

void printf(const char *fmt, ...);

#define CLINT_MTIMECMP  ((volatile uint64_t *)0x02004000)
#define CLINT_MTIME     ((volatile uint64_t *)0x0200bff8)
#define TIME_SLICE      100000UL

struct task_info *trap_handler_c(struct task_info *current)
{
    unsigned long mcause;
    __asm__ volatile("csrr %0, mcause" : "=r"(mcause));

    if (mcause == 0x80000007) {
        *CLINT_MTIMECMP = *CLINT_MTIME + TIME_SLICE;

        /* Mark current as READY — fifo_schedule will re-enqueue it */
        if (current && current->state == THREAD_RUNNING)
            current->state = THREAD_READY;

        struct schedule_result res = scheduler->schedule(current);
        if (!res.next) while (1);
        return res.next;
    }

    printf("trap: mcause=0x%lx\n", mcause);
    while (1);
}

void timer_init(void)
{
    *CLINT_MTIMECMP = *CLINT_MTIME + TIME_SLICE;
}