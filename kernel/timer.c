#include <stdint.h>
#include "pthread.h"
#include "sched.h"
#include "timer.h"
#include "sleep.h"
#include "riscv32_os.h"

void printf(const char *fmt, ...);

#define CLINT_MTIMECMP  ((volatile uint64_t *)0x02004000)
#define CLINT_MTIME     ((volatile uint64_t *)0x0200bff8)
#define TIME_SLICE      100000UL

struct task_info *trap_handler_c(struct task_info *current)
{
    unsigned long mcause = read_csr_mcause();

    if (mcause == 0x80000007) {
        *CLINT_MTIMECMP = *CLINT_MTIME + TIME_SLICE;

        sleep_timer_tick((unsigned long)*CLINT_MTIME);

        if (current && current->state == THREAD_RUNNING)
            current->state = THREAD_READY;

        struct schedule_result res = scheduler->schedule(current);
        if (!res.next) while (1);
        return res.next;
    }

    printf("trap: mcause=0x%lx mepc=0x%lx\n", mcause, read_csr_mepc());
    while (1);
}

void timer_init(void)
{
    *CLINT_MTIMECMP = *CLINT_MTIME + TIME_SLICE;
}
