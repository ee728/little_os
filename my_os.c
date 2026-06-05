#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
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





void *test_thread(void *arg)
{
	printf("test_thread: hello from thread!\n");
	pthread_exit(NULL);
}


int main()
{
	struct task_info *task;

	sched_init(SCHED_ALGO_FIFO);

	printf("sp = 0x%x\n", (unsigned int)*current_sp);

	if (pthread_create(&task, 1024, NULL, test_thread) == 0) {
		printf("main: created thread tid=%d\n", task->tid);
	}

	/* The scheduler takes over from here */
	schedule();

	printf("main: should not reach\n");
	while (1);
}
