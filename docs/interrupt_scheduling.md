# 抢占式调度实现文档

## 一、RISC-V 中断处理相关 CSR

| CSR | 地址 | 全称 | 我们的用途 |
|-----|------|------|-----------|
| `mtvec` | 0x305 | Machine Trap-Vector Base-Address | 写入 `trap_entry` 地址，指定中断/异常入口 |
| `mepc` | 0x341 | Machine Exception Program Counter | 中断发生时 CPU 自动保存被打断指令的 PC；`mret` 时跳回此处 |
| `mcause` | 0x342 | Machine Trap Cause | 中断发生时 CPU 写入原因码，软件据此判断中断类型 |
| `mstatus` | 0x300 | Machine Status | 控制全局中断使能（MIE）和权限级（MPP） |
| `mie` | 0x304 | Machine Interrupt Enable | 各中断类型的独立使能开关 |

### mstatus 相关位域

```
 31        12 11     7 6    3 2   0
┌──────────┬──┬──────┬──┬────┬──┬───┐
│   ...    │MPP│      │MPIE│   │MIE│
│          │12:11│    │ 7  │   │ 3 │
└──────────┴──┴──────┴──┴────┴──┴───┘
```

| 位域 | 位 | 说明 |
|------|---|------|
| **MIE** | 3 | Machine Interrupt Enable。全局中断使能，=0 时所有 M 模式中断被屏蔽 |
| **MPIE** | 7 | Machine Previous Interrupt Enable。进入陷阱时 CPU 把 MIEs 旧值拷到这里，`mret` 时拷回 MIE |
| **MPP** | 12:11 | Machine Previous Privilege。进入陷阱前的权限级，=0b11 表示 Machine 模式 |

### mie 相关位

| 位域 | 位 | 说明 |
|------|---|------|
| **MTIE** | 7 | Machine Timer Interrupt Enable。时钟中断的独立开关 |

---

## 二、CLINT 定时器寄存器

CLINT（Core-Local Interruptor）位于 QEMU virt 平台的 `0x02000000`。我们只用其中两个 64 位寄存器：

| 寄存器 | 地址 | 宽度 | 属性 | 说明 |
|--------|------|------|------|------|
| `mtime` | 0x0200bff8 | 64-bit | 只读 | 固定频率递增的计数器（QEMU virt 上 ~10MHz） |
| `mtimecmp` | 0x02004000 | 64-bit | 读写 | 比较寄存器，当 `mtime >= mtimecmp` 时定时器中断变为 pending |

关键行为：
- 定时器中断是 **level-triggered** 且**一次性**：触发后必须重新写 `mtimecmp` 才会再次触发
- 读取 `mtime` 后加时间片长度，写入 `mtimecmp`，即可安排下一次中断
- RV32 上 64 位访问拆成两次 32 位 load/store，顺序由编译器决定

---

## 三、中断发生时 RISC-V CPU 做了什么

当任意中断/异常触发时（无论 MIE 是否使能），CPU 自动完成以下操作。这里以我们的场景（Machine 模式运行时收到时钟中断）为例：

### 硬件自动操作

```
① mepc = 被中断指令的 PC
   保存断点，mret 时跳回这里

② mcause = 0x80000007
   bit31=1 表示中断
   低 7 位=7 表示 Machine Timer

③ mstatus.MPIE = mstatus.MIE
   把旧的 MIE 值（=1，因为线程正在跑）存到 MPIE

④ mstatus.MIE = 0
   关全局中断，防止嵌套

⑤ mstatus.MPP = 0b11
   记录进入陷阱前的权限级（Machine）

⑥ PC = mtvec
   跳转到 trap_entry 开始执行软件处理
```

### 此时各寄存器的含义

| 寄存器 | 值 | 含义 |
|--------|----|------|
| `mepc` | 线程被打断那条指令的 PC | mret 后要从这里继续 |
| `mcause` | 0x80000007 | 告诉 handler：这是 Machine Timer 中断 |
| `mstatus.MIE` | 0 | 中断已关闭，handler 里安全 |
| `mstatus.MPIE` | 1 | 保存了中断前的 MIE 值，mret 时恢复 |
| `mstatus.MPP` | 0b11 | 进入前是 Machine 模式 |

### `mret` 指令的行为

```
① mstatus.MIE = mstatus.MPIE   恢复中断使能
② mstatus.MPIE = 1             重置 MPIE
③ 权限级 = mstatus.MPP         切回 Machine 模式
④ PC = mepc                    跳回断点
```

---

## 四、抢占式调度如何基于这个机制实现

### 核心思路

每个线程的栈顶预留一个 **136 字节的陷阱帧**。帧里存放该线程被中断/切换时的完整寄存器状态（包括 `mepc` 和 `mstatus`）。调度器要做的事情就是：

**把当前线程的帧保存好，把 mret 的目标换成下一个线程的帧。**

### 4.1 线程初始化——伪造一个"被中断"的假帧

```
  线程栈顶（高地址）
┌─────────────────────┐
│   线程栈空间         │
│                     │
├─────────────────────┤ ← task->sp 指向这里
│   ra  = entry       │  offset 0
│   a0  = arg         │  offset 32
│   tp  = task        │  offset 116
│   sp  = 帧基址      │  offset 120
│  ───────────────    │
│  mepc = entry       │  offset 124  ← 伪造的断点
│  mstatus = 0x1880   │  offset 128  ← MIE=0, MPIE=1, MPP=11
└─────────────────────┘
  低地址
```

`0x1880` 模拟了"被陷阱保护后的 mstatus"——MIE=0（当前关中断），MPIE=1（这样 mret 后 MIE=1）。

### 4.2 第一次启动——伪装成"从陷阱返回"

```asm
trap_start:
    lw   sp, 0(a0)       // sp = task->sp
    lw   t0, 124(sp)     // 从帧里取出 mepc = entry
    csrw mepc, t0        // 设置"陷阱返回地址"
    lw   t0, 128(sp)     // 取出 mstatus = 0x1880
    csrw mstatus, t0     // MIE=0, MPIE=1, MPP=11
    RESTORE_ALL_REGISTERS
    addi sp, sp, 136
    mret                  // ★ MIE = MPIE = 1（中断打开）
                          //    PC = mepc = entry
                          //    线程开始执行
```

`mret` 在这不做"中断返回"，而做**线程入口跳转**。

### 4.3 时钟中断——偷梁换柱

```
线程 A 跑着 → 10ms timer 触发
                ↓
          CPU 硬件自动保存 mepc/mcause/mstatus
                ↓
          trap_entry 汇编：
            ① SAVE_ALL  → 线程 A 的帧（含 real mepc = 线程 A 的断点）
            ② task→sp   = 帧地址（存档）
            ③ call trap_handler_c
                ↓
          trap_handler_c（C 函数）：
            ① mtimecmp = mtime + 100000    // 重新装填定时器
            ② current→state = READY        // 当前线程让出 CPU
            ③ scheduler→schedule()         // 从就绪队列选下一个
            ④ return next                   // 返回 struct task_info *
                ↓
          trap_entry 汇编：
            ① sp = next→sp         // ★ 栈指针切到下一个线程
            ② tp = next             // ★ current_task() 指向新线程
            ③ 从 next 的帧读取 mepc
               csrw mepc, t0        // ★ 把 mepc 换成 next 的断点
            ④ 从 next 的帧读取 mstatus
               csrw mstatus, t0
            ⑤ RESTORE_ALL_REGISTERS // 恢复 next 的寄存器
            ⑥ mret                  // ★ PC = mepc = next 的断点
                                    //    MIE = MPIE = 1
                                    //    线程 B 接着跑
```

这里的关键是第 ③ 步——`mepc` 被换成了下一个线程的帧里保存的 PC。无论是新线程第一次跑（mepc=entry），还是老线程被抢占后恢复（mepc=真实的断点），mret 都会跳到正确的位置继续。

### 4.4 两次时钟中断流程图

```
时间轴
↓
线程 A 跑            ┌──────────────────────────┐
  printf(...)         │ mtimecmp = mtime + 100000│
  count++             │ A→state = READY          │
  ...                 │ 选 B (或 A 自己)          │
  ── 10ms ─────────→  │ mepc = B 的断点           │
  timer 中断          │ mret → B                  │
  trap_entry ──────→  └──────────────────────────┘
  偷梁换柱                              ↓
                                     线程 B 跑
                                       ...
                                       ── 10ms ──→
                                       timer 中断
                                       trap_entry
                                       ┌──────────────────────────┐
                                       │ mtimecmp = mtime + 100000│
                                       │ B→state = READY          │
                                       │ 选下一线程                │
                                       │ mepc = ...               │
                                       │ mret → ...               │
                                       └──────────────────────────┘
```

### 4.5 `ret` vs `mret` 两条路径

| | `ctx_switch` / `ctx_start` | `trap_entry` |
|---|---|---|
| 触发 | C 函数调用 | 硬件中断 |
| 保存 PC | `ra`（call 指令自动） | `mepc`（CPU 自动） |
| 恢复 PC | `ret` → `ra` | `mret` → `mepc` |
| mstatus | 不涉及 | 保存/恢复 |
| 帧大小 | 136 字节 | 136 字节 |
| 适用 | FIFO 协作切换 | RR 抢占切换 |

两者帧格式偏移 0-120 完全兼容，差异只在偏移 124/128 的 mepc/mstatus。协作路径不用这两个字段，所以留空（0）也没问题。

---

## 五、关键文件索引

| 文件 | 功能 |
|------|------|
| `arch/riscv32/trap.s` | trap_entry（mtvec 入口）和 trap_start（首次启动）的汇编实现 |
| `kernel/timer.c` | CLINT 定时器初始化、trap_handler_c（C 级别的调度逻辑） |
| `kernel/sched.c` | 调度框架、空闲线程创建、sched_init |
| `kernel/sched_fifo.c` | 8 级优先级 TAILQ 就绪队列 FIFO 调度算法 |
| `kernel/pthread.c` | thread_stack_init（136 字节陷阱帧初始化） |
| `arch/riscv32/riscv32_startup.s` | ctx_switch/ctx_start（协作式切换，也用 136 字节帧） |