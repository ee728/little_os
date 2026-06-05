#ifndef _RISCV32_OS_H_
#define _RISCV32_OS_H_

#include <sys/queue.h>


void ctx_switch(unsigned long ** old_sp , unsigned long * new_sp);

 static volatile unsigned long *current_sp = (unsigned long *)0x801ffff0;

static const void * cuurent_sp(void);


#endif

// comment placeholder to read the file
