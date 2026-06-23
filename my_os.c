#include <stdarg.h>
#include <stdio.h>
#include "riscv32_os.h"
#include "pthread.h"
#include "sched.h"


void * test_func(void *arg)
{
    int *num = (int *)arg;
    int i = 0;
    printf("%s:num: %d  ,times = %d\n", __func__, *num, i);

    while (1) {
        if (i%50000000 == 0) {
            printf("%s:num: %d  ,times = %d\n", __func__, *num, i);
        }
        i++;
    }
    return NULL;
}

void * test_func2(void *arg)
{
    int *num = (int *)arg;
    int i = 0;
    printf("%s:num: %d  ,times = %d\n", __func__, *num, i);

    while (1) {
        if (i%50000000 == 0) {
            printf("%s:num: %d  ,times = %d\n", __func__, *num, i);
        }
        i++;
    }
    return NULL;
}

void * yield_func(void *arg)
{
    while (1) {
    }
}

struct task_info *task;
struct task_info *task2;
struct task_info *task3;

int main()
{
    int num1 = 42;
	int num2 = 84;
	MLFQ_sched_ops.ops.init(&MLFQ_sched_ops.ops);
	task2 = task_create(test_func2, 0, &num2, 2048);
	task = task_create(test_func, 0, &num1, 2048);
	task3 = task_create(yield_func, 6, NULL, 2048); /*空闲任务 */
	printf("hello world\n");
	riscv32_timer_init(NULL);
	while (1);
}
