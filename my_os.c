#include <stdarg.h>
#include "riscv32_os.h"
#include "pthread.h"

void * test_func(void *arg)
{
    int *num = (int *)arg;
    int i = 0;
    printf("%s:num: %d  ,times = %d\n", __func__, *num, i);

    while (1) {
        printf("%s:num: %d  ,times = %d\n", __func__, *num, i);
        i++;
    }
    return NULL;
}

struct task_info *task;

int main()
{
	int num = 42;
	task = task_create(test_func, &num,2048);
	riscv32_timer_init(NULL);
	while (1);
}
