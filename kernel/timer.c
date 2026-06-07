#include <stdint.h>
#include "pthread.h"
#include "sched.h"

/* printf is provided by subsystem/terminnal/terminal.c */
void printf(const char *fmt, ...);

/* CLINT memory-mapped registers (QEMU virt, single core) */
#define CLINT_MTIMECMP  ((volatile uint64_t *)0x02004000)
#define CLINT_MTIME     ((volatile uint64_t *)0x0200bff8)

/* Time slice: 10 ms @ 10 MHz */
#define TIME_SLICE      100000UL

struct task_info *trap_handler_c(struct task_info *current)
{
    unsigned long mcause;
    __asm__ volatile("csrr %0, mcause" : "=r"(mcause));

    if (mcause == 0x80000007) {
        *CLINT_MTIMECMP = *CLINT_MTIME + TIME_SLICE;

        if (current && current->state == THREAD_RUNNING) {
            current->state = THREAD_READY;
            scheduler->add_task(current);
        }

        struct schedule_result res = scheduler->schedule(current);
        if (!res.next) {
            while (1);
        }

        return res.next;
    }

    printf("trap: mcause=0x%lx at mepc=0x", mcause);
    {
        unsigned long mepc_val;
        __asm__ volatile("csrr %0, mepc" : "=r"(mepc_val));
        printf("%lx\n", mepc_val);
    }
    while (1);
}

void timer_init(void)
{
    *CLINT_MTIMECMP = *CLINT_MTIME + TIME_SLICE;
}