#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/queue.h>

#include "riscv32_os.h"

int pid = 0;

size_t strlen(const char *s)
{
	size_t len = 0;
	while (*s++)
		len++;
	return len;
}

void terminal_write(const char *str, int len);
void printf(const char *fmt, ...);

/* Heap start and end are defined in library/elf/{egos/app}.lds. */
extern char __heap_start, __heap_end;
static char *brk = &__heap_start;

/* malloc() and free() are linked from the compiler's C library;
 * malloc() and free() manage the memory region [&__heap_start, brk).
 * If malloc() finds it too small, malloc() will call _sbrk() to increase brk.
 */

char *_sbrk(int size)
{
	if (brk + size > (char *)&__heap_end)
	{
		printf("_sbrk: heap grows too large\n\r");
		*(int *)(0) = 1; /* Trigger a memory exception. */
	}

	char *old_brk = brk;
	brk += size;
	return old_brk;
}

enum proc_status
{
	PROC_UNUSED,
	PROC_READY,
	PROC_RUNNING,
	PROC_RUNNABLE,
};

typedef void * (*thread_task)(void *);

struct task_info
{
	unsigned long * sp;
	unsigned int pid;
	enum proc_status status;
	void * data;
	thread_task task;
	unsigned char * stack_addr;
 }__attribute__((aligned(32)));



int pthread_create(struct task_info * task , unsigned int stack_size , void * data , thread_task task_thread)
{
	unsigned size = 32*(stack_size/32)+32*((stack_size%32) != 0);
	task = malloc(sizeof(struct task_info) + size);
	pid++;
	task->sp = (unsigned long *)((unsigned char *)task + (sizeof(struct task_info) + size));
	task->pid = pid;
	task->data = data;
	task->task = task_thread;
	task->stack_addr = (unsigned char *)task + sizeof(struct task_info);
	task->status = PROC_UNUSED;

	return 0;
}


void * test_thread(void * data)
{
	printf("hello world\n");
}


int main()
{
	char * data = "hello world\n";
	printf("sp = 0x%x\n", (unsigned long *)(*current_sp));
	struct task_info * task = NULL;
	pthread_create (task,4096,task,test_thread);
	return 0;
}

/* Newlib syscall stubs (bare-metal) */
int _close(int file)
{
	return -1;
}

int _lseek(int file, int ptr, int dir)
{
	return 0;
}

int _read(int file, char *ptr, int len)
{
	return 0;
}

int _write(int file, char *ptr, int len)
{
	terminal_write((const char *)ptr, len);
	return len;
}
