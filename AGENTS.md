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
