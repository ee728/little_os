#include "sleep.h"
#include "wait.h"
#include "sched.h"
#include "riscv32_os.h"
#include <stdint.h>

#define CLINT_MTIME  ((volatile uint64_t *)0x0200bff8)

static struct wait_queue sleep_wq;
static int sleep_wq_inited = 0;

void sleep(unsigned int ms)
{
    struct task_info *self = current_task();
    unsigned long flags;
    unsigned long wakeup_mtime;

    if (!self)
        while (1);

    if (!sleep_wq_inited) {
        wq_init(&sleep_wq);
        sleep_wq_inited = 1;
    }

    flags = intr_disable();
    wakeup_mtime = (unsigned long)(*CLINT_MTIME) + ms * 10000UL;
    wq_enqueue(&sleep_wq, self, wakeup_mtime);
    intr_restore(flags);

    wait_for_interrupt();
}

void sleep_timer_tick(unsigned long mtime_now)
{
    if (!sleep_wq_inited)
        return;
    wq_timeout_check(&sleep_wq, mtime_now);
}
