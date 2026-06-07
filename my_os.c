#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/queue.h>

#include "riscv32_os.h"
#include "pthread.h"
#include "sched.h"

size_t strlen(const char *s)
{
	size_t len = 0;
	while (*s++)
		len++;
	return len;
}

void terminal_write(const char *str, int len);
void printf(const char *fmt, ...);

void *test_thread1(void *arg)
{
	int count = 0;
	while (count < 5) {
		printf("thread1: running count=%d\n", count);
		count++;
		/* No sched_yield — timer preempts automatically */
	}
	printf("thread1: exiting\n");
	pthread_exit(NULL);
}

void *test_thread2(void *arg)
{
	int count = 0;
	while (count < 5) {
		printf("thread2: running count=%d\n", count);
		count++;
	}
	printf("thread2: exiting\n");
	pthread_exit(NULL);
}

int main()
{
	struct task_info *t1, *t2;

	sched_init(SCHED_ALGO_RR);

	printf("sp = 0x%x\n", (unsigned int)*current_sp);

	pthread_create(&t1, 1024, NULL, test_thread1);
	printf("main: created thread1 tid=%d\n", t1->tid);

	pthread_create(&t2, 1024, NULL, test_thread2);
	printf("main: created thread2 tid=%d\n", t2->tid);

	printf("starting RR scheduler...\n");

	/* Start the first thread (trap_start + mret) */
	schedule();

	printf("main: should not reach\n");
	while (1);
}