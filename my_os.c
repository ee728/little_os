#include <stdarg.h>
#include <stdio.h>
#include "riscv32_os.h"
#include "pthread.h"
#include "sched.h"

/*
 * 综合测试：验证抢占式调度、不同时长的 sleep/wakeup、suspend/resume、线程退出
 *
 * 优先级布局（数字越小优先级越高）：
 *   test_worker    (prio 0) — 持续工作，sleep 80 tick
 *   test_sleeperA  (prio 1) — sleep 30 tick
 *   test_sleeperB  (prio 1) — sleep 60 tick
 *   test_suspend   (prio 2) — 每 3 次迭代 suspend 自己，由 exiter 唤醒
 *   test_exiter    (prio 3) — 运行 3 次后自行退出
 *   yield_func     (prio 6) — 空闲任务
 */

struct task_info *suspend_task;

void *test_worker(void *arg)
{
	int i = 0;
	while (1) {
		printf("[WORKER] i=%d\n", i);
		task_sleep(80);
		i++;
	}
}

void *test_sleeperA(void *arg)
{
	int i = 0;
	while (1) {
		printf("[SLEEPER-A] i=%d\n", i);
		task_sleep(30);
		i++;
	}
}

void *test_sleeperB(void *arg)
{
	int i = 0;
	while (1) {
		printf("[SLEEPER-B] i=%d\n", i);
		task_sleep(60);
		i++;
	}
}

void *test_suspend_self(void *arg)
{
	int i = 0;
	while (1) {
		printf("[SUSPEND] i=%d\n", i);
		if (i % 3 == 0) {
			printf("[SUSPEND] suspending self, waiting for resume...\n");
			task_suspend();
			printf("[SUSPEND] resumed! i=%d\n", i);
		}
		task_sleep(50);
		i++;
	}
}

void *test_exiter(void *arg)
{
	int i = 0;
	while (i < 3) {
		printf("[EXITER] i=%d\n", i);
		if (suspend_task)
			task_resume(suspend_task);
		task_sleep(20);
		i++;
	}
	printf("[EXITER] done, exiting now!\n");
	return NULL;
}

void *idle_task(void *arg)
{
	while (1)
		;
}

struct task_info *t1, *t2, *t3, *t4, *t5, *t6;

int main()
{
	MLFQ_sched_ops.ops.init(&MLFQ_sched_ops.ops);

	t1 = task_create(test_worker,     0, NULL, 2048);
	t2 = task_create(test_sleeperA,   1, NULL, 2048);
	t3 = task_create(test_sleeperB,   1, NULL, 2048);
	t4 = task_create(test_suspend_self, 2, NULL, 2048);
	t5 = task_create(test_exiter,     3, NULL, 2048);
	t6 = task_create(idle_task,       6, NULL, 2048);

	suspend_task = t4;

	printf("=== my_os feature test ===\n");
	printf("prio 0: WORKER  sleep 80\n");
	printf("prio 1: SLEEPER-A sleep 30, SLEEPER-B sleep 60\n");
	printf("prio 2: SUSPEND sleep 50, self-suspend every 3 iters\n");
	printf("prio 3: EXITER  sleep 20, resume SUSPEND, exit after 3 iters\n");

	riscv32_vector_init();
	riscv32_enable_timer_interrupt();
	riscv32_enable_irq();

	while (1)
		;
}
