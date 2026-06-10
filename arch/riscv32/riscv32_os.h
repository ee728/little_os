#ifndef _RISCV32_OS_H_
#define _RISCV32_OS_H_

#include <sys/queue.h>

#define CLINT_BASE      0x02000000UL
#define CLINT_MTIMECMP  (CLINT_BASE + 0x4000)
#define CLINT_MTIME     (CLINT_BASE + 0xbff8)

#define MTIE 0x80   // bit 7
#define MIE  0x8    // bit 3

void __timer_init(void);


void ctx_switch(unsigned long ** old_sp , unsigned long * new_sp);
void timer_init(void);

static volatile unsigned long *current_sp = (unsigned long *)0x801ffff0;

static const void * cuurent_sp(void);


#endif

// comment placeholder to read the file
