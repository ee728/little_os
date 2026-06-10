# AGENTS.md

RISC-V RTOS running on QEMU virt platform (`rv32ima_zicsr`, `ilp32`).

## Build & Run

```bash
make          # → out/my_os.bin
make qemu     # QEMU (no graphic, -smp 1 -m 4M, ns16550 UART at 0x10000000)
make clean    # rm -rf out/
```

Makefile toolchain paths:
- CC: `tool_chain/xpack-riscv-none-elf-gcc-14.2.0-3/bin/riscv-none-elf-gcc`
- QEMU: `tool_chain/xpack-qemu-riscv-8.2.2-1/bin/qemu-system-riscv32`

No toolchain installation needed; everything is in `tool_chain/` (gitignored).

## Editor (clangd)

```bash
make compiledb    # generate compile_commands.json once, then Zed/VS Code clangd works
```

`.clangd` strips `-march=rv32ima_zicsr -mabi=ilp32` from `compile_commands.json` because clangd on x86_64 cannot parse RISC-V target flags. No extra clangd flags needed in Zed config.

## Key Config

- RAM: `0x80000000` (2MB), stack top `0x80400000`
- UART (ns16550): `0x10000000` — `terminal_write()` writes directly here
- Linker script: `arch/riscv32/riscv32_os.lds`
- Entry: `_start` → `main`, no libc startup, newlib syscall stubs in `kernel/syscall.c`
- Assembly files use `.s` extension (not `.S`)
- `printf()` is implemented in `subsystem/terminnal/terminal.c` (not from libc)

## Source Layout

| Directory | Role |
|---|---|
| `arch/riscv32/` | startup `.s`, linker script, context switch, headers, timer stub |
| `kernel/` | pthread, scheduler (FIFO), syscall stubs |
| `subsystem/terminnal/` | terminal_write, printf (mini implementation) |
| `driver/device/` | device/driver framework (stub) |
| `driver/tty/` | TTY/UART (stub) |

## Makefile Mechanics

- `SRC_DIRS` declares source directories; `.c` files are collected via `$(wildcard)`.
  Add new source dirs to `SRC_DIRS` in the Makefile.
- Header include paths are auto-derived from `SRC_DIRS` + `arch/riscv32`.
- Links with `-lc -lgcc` from the cross toolchain (provides `sys/queue.h`, etc.).

## Context Switch

Assembly macros in `arch/riscv32/riscv32_startup.s`:
- `SAVE_ALL_REGISTERS` / `RESTORE_ALL_REGISTERS` — 128-byte frame (all 32 regs)
- `ctx_start(a0=thread_sp_ptr, a1=new_sp)` — save dummy frame, load new sp, restore, ret → enters thread
- `ctx_switch(a0=old_sp_ptr, a1=new_sp)` — save current, load new, ret
- TP (x4) = `current_task()` — stored at sp+116 in save frame, set on stack init
- Stack layout per thread: `[task_info | stack | 128-byte save frame]`, aligned to `stack_size` (power of 2)

## Implementation Status

**Done** — Phase 1: Stack + task_info. Phase 2: FIFO scheduler (8 priorities, idle thread at prio 7, `sched_yield`). Verified with two-thread yield demo.

**Stubs (empty or near-empty):** `kernel/kernel.c`, `driver/tty/qemu_uart.c`, `driver/tty/tty_uart.c`, `driver/device/device.c`, `arch/riscv32/timer.c`, `arch/riscv32/tarp.s` (trap test label only).

**TODO:**
- [ ] RR scheduler (needs CLINT timer interrupt)
- [ ] Mutex, condvar, pthread_join (block/wakeup primitives)
- [ ] Preemptive scheduling (timer IRQ, interrupt-safe context switch)
- [ ] `pthread_setschedparam/getschedparam`

## Scheduler Notes

- Single algorithm selected at boot via `sched_init(SCHED_ALGO_FIFO)`. No runtime policy switching.
- No timer interrupts yet → no preemption. RR is blocked on CLINT driver.
- `sched.c` creates the idle thread (WFI loop) during init.
