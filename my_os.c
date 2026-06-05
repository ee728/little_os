#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/queue.h>

 #include "riscv32_os.h"
 #include "pthread.h"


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
	unsigned long *saved_sp = NULL;

	printf("sp = 0x%x\n", (unsigned int)*current_sp);

	if (pthread_create(&task, 1024, NULL, test_thread) == 0) {
		printf("main: created thread tid=%d, sp=0x%x\n",
		       task->tid, (unsigned int)task->sp);
		ctx_switch(&saved_sp, task->sp);
	}

	printf("main: back from thread switch\n");
	while (1);
}
