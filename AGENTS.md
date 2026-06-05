# AGENTS.md

简易 RISC-V RTOS，运行在 QEMU virt 平台。

## 目录结构

- `my_os.c` — 主入口文件
- `arch/riscv32/` — 架构层（startup、链接脚本、头文件、上下文切换）
- `kernel/` — 内核层（pthread 等，目前为 stub）
- `driver/device/` — 设备/驱动框架（目前为 stub）
- `driver/tty/` — TTY/UART 驱动（目前为 stub）
- `subsystem/terminnal/` — 终端子系统（terminal_write）
- `include/` — 公共头文件目录（目前为空）
- `tool_chain/` — 预编译交叉工具链（gitignored，不要修改）
- `out/` — 构建产物（gitignored）

## 构建 & 运行

```bash
make          # 编译生成 out/my_os.bin
make qemu     # 在 QEMU 上运行
make clean    # 清理 out/
```

## 工具链

所有工具都在 `tool_chain/` 下，无需系统安装：
- `tool_chain/xpack-riscv-none-elf-gcc-14.2.0-3/bin/riscv-none-elf-gcc` — 交叉编译器
- `tool_chain/xpack-qemu-riscv-8.2.2-1/bin/qemu-system-riscv32` — QEMU 模拟器

## 关键配置

- 架构：`riscv32`，`rv32ima_zicsr`，`ilp32`
- 内存：RAM `0x80000000` (2MB)，栈顶 `0x80400000`
- UART MMIO：`0x10000000`（QEMU virt 默认 ns16550）
- 链接脚本：`arch/riscv32/riscv32_os.lds`
- 启动入口：`_start` → `main`，无标准 libc 启动

## 重要说明

- `Makefile` `SRC_DIRS` 列表源目录，`$(wildcard)` 自动收集 `.c` 文件，新增目录在 `SRC_DIRS` 中添加一行即可
- `.h` 搜索路径自动从 `SRC_DIRS` 推导
- `.h` 文件可能依赖 `<sys/queue.h>`（交叉工具链自带）
- 上下文切换原语在汇编文件中：`ctx_start(a0=thread_sp_ptr, a1=new_sp)`、`ctx_switch(a0=old_sp_ptr, a1=new_sp)`
## 当前实现状态

### 已完成

**Phase 1 — 内核栈 + task_info 重构**

- 8 级线程优先级（0 最高 / 7 最低），定义在 `kernel/pthread.h`
- `struct task_info`：含 sp、tid、state、priority、stack_size、entry、arg、retval、mem_base、runq_link
- 方案 A 栈布局：`task_info` 和线程栈一块分配，按 `stack_size`（2 的幂）对齐，从 SP 可反推 task
- `thread_stack_init()`：初始化新线程的栈帧（ra=entry, a0=arg, sp=栈顶, tp=task）
- `pthread_create()`：分配对齐内存、初始化 task_info、初始化栈帧、入调度队列
- `pthread_exit()`：标记 THREAD_EXITED → `schedule()`
- `current_task()`：通过 RISC-V `tp` 寄存器（x4）定位当前线程
- newlib syscall 桩移到 `kernel/syscall.c`

**Phase 2 — 上下文切换 + 调度器**

- 调度器框架 `kernel/sched.h`：`struct sched_ops` 接口（init/add_task/schedule/tick）
- `sched_init(enum sched_algorithm algo)` 统一初始化（目前 FIFO）
- FIFO 实现 `kernel/sched_fifo.c`：8 级优先级 TAILQ，`fifo_schedule()` 从最高优先级的非空队列取线程
- `schedule()` 内核入口：`scheduler->schedule(prev)` + `ctx_switch`
- `sched_yield()`：标记 RUNNING→READY，重新入队，切换下一线程
- idle 线程：优先级 7（SCHED_PRIORITY_MIN），WFI 空转，`sched_init()` 时自动创建
- 两线程 yield 切换已验证通过

### 当前演示输出

```
sp = 0x80400000
main: created thread1 tid=1
main: created thread2 tid=2
thread1: running count=0
thread2: running count=0
thread1: running count=1
thread2: running count=1
thread1: running count=2
thread2: running count=2
thread1: exiting
thread2: exiting
```

## TODO（待继续）

### Phase 2 — 调度器

- [ ] RR 调度器实现（基于时间片轮转，需定时器中断）
- [ ] `pthread_setschedparam/getschedparam`（暂缓，需多策略调度器设计）

### Phase 3 — 阻塞/同步原语

- [ ] 线程阻塞/唤醒（block_on / wakeup）
- [ ] 基于等待队列的 mutex
- [ ] 条件变量
- [ ] `pthread_join`

### Phase 4 — 抢占式调度

- [ ] CLINT 定时器中断 + 时间片轮转
- [ ] 中断安全上下文切换

## 技术备忘

- 上下文切换汇编：`SAVE_ALL_REGISTERS` 保存所有通用寄存器（128 字节栈帧），`RESTORE_ALL_REGISTERS` 恢复
- `ctx_switch(a0=old_sp_ptr, a1=new_sp)`：存旧 SP、装新 SP、恢复所有寄存器、ret
- TP（x4）用于 `current_task()`，栈帧初始化时写入 offset 116，上下文切换自动保存恢复
- 当前调度器只有 FIFO，系统初始化时选一次算法，不允许多策略共存
- 无定时器中断，所以无抢占，RR 依赖 CLINT 驱动
- 所有 .c 文件放 `kernel/` 目录会被 Makefile 自动发现（`SRC_DIRS` 已包含 kernel）
