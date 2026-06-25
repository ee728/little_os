#include <stdarg.h>
#include <stdio.h>
#include "riscv32_os.h"
#include "pthread.h"
#include "sched.h"
#include "sys/_intsup.h"

void * test_func(void *arg)
{
    int *num = (int *)arg;
    int i = 0;
    while (1) {
        printf("%s:num: %d  ,times = %d\n", __func__, *num, i);
        task_sleep(100);
        i++;
    }
    return NULL;
}

void * test_func2(void *arg)
{
    int *num = (int *)arg;
    int i = 0;

    while (1) {
        printf("%s:num: %d  ,times = %d\n", __func__, *num, i);
        task_sleep(100);
        i++;
    }
    return NULL;
}

void * test_func3(void *arg)
{
    int *num = (int *)arg;
    int i = 0;

    while (1) {
        printf("%s:num: %d  ,times = %u\n", __func__, *num, i);
        task_sleep(100);
        i++;
    }
    return NULL;
}

void * yield_func(void *arg)
{
    while (1) {
        /*作为空闲任务函数，它永远无法休眠 */
    }
}

struct task_info *task;
struct task_info *task2;
struct task_info *task3;
struct task_info *task4;

int main()
{
	int num1 = 42;
	int num2 = 84;
	int num3 = 160;
	MLFQ_sched_ops.ops.init(&MLFQ_sched_ops.ops);
	task = task_create(test_func, 0, &num1, 2048);
	task2 = task_create(test_func2, 1, &num2, 2048);
	task4 = task_create(test_func3, 1, &num3, 2048);
	task3 = task_create(yield_func, 6, NULL, 2048); /*空闲任务 */
	printf("hello world\n");
	riscv32_vector_init();
	riscv32_enable_timer_interrupt();
	riscv32_enable_irq();

	while (1);
}
