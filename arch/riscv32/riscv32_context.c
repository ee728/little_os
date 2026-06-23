#include "riscv32_os.h"
#include "pthread.h"
#include "stdlib.h"
#include <string.h>

// ── Architecture-specific: raw save frame (132 bytes / 33 words) ──

void riscv32_task_stack_init(unsigned long *sp, task_func thread, void *arg)
{
    sp[31] = (unsigned long)thread;          // offset 124: mepc
    sp[8]  = (unsigned long)arg;             // offset  32: a0
    sp[30] = (unsigned long)sp;              // offset 120: saved sp = sp (mret后 +132 = 栈顶)
}

__attribute__((naked))
void riscv32_task_stack_save(unsigned long *sp)
{
    asm volatile(
        "addi sp, sp, -132\n"
        "sw   ra,   0(sp)\n"
        "sw   t0,   4(sp)\n"
        "sw   t1,   8(sp)\n"
        "sw   t2,  12(sp)\n"
        "sw   t3,  16(sp)\n"
        "sw   t4,  20(sp)\n"
        "sw   t5,  24(sp)\n"
        "sw   t6,  28(sp)\n"
        "sw   a0,  32(sp)\n"
        "sw   a1,  36(sp)\n"
        "sw   a2,  40(sp)\n"
        "sw   a3,  44(sp)\n"
        "sw   a4,  48(sp)\n"
        "sw   a5,  52(sp)\n"
        "sw   a6,  56(sp)\n"
        "sw   a7,  60(sp)\n"
        "sw   s0,  64(sp)\n"
        "sw   s1,  68(sp)\n"
        "sw   s2,  72(sp)\n"
        "sw   s3,  76(sp)\n"
        "sw   s4,  80(sp)\n"
        "sw   s5,  84(sp)\n"
        "sw   s6,  88(sp)\n"
        "sw   s7,  92(sp)\n"
        "sw   s8,  96(sp)\n"
        "sw   s9, 100(sp)\n"
        "sw   s10,104(sp)\n"
        "sw   s11,108(sp)\n"
        "sw   gp, 112(sp)\n"
        "sw   tp, 116(sp)\n"
        "sw   sp, 120(sp)\n"
        "csrr t0, mepc\n"
        "sw   t0, 124(sp)\n"

        "lw   t0, 32(sp)\n"             // t0 = 原始 a0 = 目标 save frame 地址
        "mv   t1, sp\n"                 // source = 当前栈 frame
        "mv   t2, t0\n"                 // dest
        "li   t3, 33\n"                 // 33 words = 132 bytes
        "1:\n"
        "lw   t4, 0(t1)\n"
        "sw   t4, 0(t2)\n"
        "addi t1, t1, 4\n"
        "addi t2, t2, 4\n"
        "addi t3, t3, -1\n"
        "bnez t3, 1b\n"

        "addi sp, sp, 132\n"
        "ret\n"
    );
}

__attribute__((naked))
void riscv32_task_stack_restore(unsigned long *sp)
{
    asm volatile(
        "mv   sp, a0\n"                 // sp = save frame base
        "lw   ra,   0(sp)\n"
        "lw   t0,   4(sp)\n"
        "lw   t1,   8(sp)\n"
        "lw   t2,  12(sp)\n"
        "lw   t3,  16(sp)\n"
        "lw   t4,  20(sp)\n"
        "lw   t5,  24(sp)\n"
        "lw   t6,  28(sp)\n"
        "lw   a0,  32(sp)\n"
        "lw   a1,  36(sp)\n"
        "lw   a2,  40(sp)\n"
        "lw   a3,  44(sp)\n"
        "lw   a4,  48(sp)\n"
        "lw   a5,  52(sp)\n"
        "lw   a6,  56(sp)\n"
        "lw   a7,  60(sp)\n"
        "lw   s0,  64(sp)\n"
        "lw   s1,  68(sp)\n"
        "lw   s2,  72(sp)\n"
        "lw   s3,  76(sp)\n"
        "lw   s4,  80(sp)\n"
        "lw   s5,  84(sp)\n"
        "lw   s6,  88(sp)\n"
        "lw   s7,  92(sp)\n"
        "lw   s8,  96(sp)\n"
        "lw   s9, 100(sp)\n"
        "lw   s10,104(sp)\n"
        "lw   s11,108(sp)\n"
        "lw   gp, 112(sp)\n"
        "lw   tp, 116(sp)\n"
        "lw   t0, 124(sp)\n"            // mepc → CSR（sp 还没动）
        "csrw mepc, t0\n"
        "lw   sp, 120(sp)\n"            // sp 最后加载
        "addi sp, sp, 132\n"
        "mret\n"
    );
}

// ── Context wrappers (arch-independent) ──

void riscv32_context_init(struct task_context *ctx, task_func thread, void *arg, unsigned long stack_size)
{
    ctx->thread = thread;
    ctx->arg = arg;
    ctx->stack_size = stack_size;
    ctx->ops = riscv32_ops;
    ctx->retval = NULL;
    ctx->stack = malloc(stack_size);
    memset(ctx->stack, 0, stack_size);

    unsigned long *sp = (unsigned long *)(ctx->stack + stack_size) - 33;
    riscv32_task_stack_init(sp, thread, arg);
}

void riscv32_context_save(struct task_context *ctx)
{
    unsigned long *sp = (unsigned long *)(ctx->stack + ctx->stack_size) - 33;
    riscv32_task_stack_save(sp);
}

void riscv32_context_restore(struct task_context *ctx)
{
    unsigned long *sp = (unsigned long *)(ctx->stack + ctx->stack_size) - 33;
    riscv32_task_stack_restore(sp);     // 永不返回
}

void riscv32_context_destroy(struct task_context *ctx)
{
    free(ctx->stack);
    ctx->stack = NULL;
    ctx->stack_size = 0;
    ctx->thread = NULL;
    ctx->arg = NULL;
    ctx->retval = NULL;
}

struct task_context_ops riscv32_ops = {
    .init = riscv32_context_init,
    .save = riscv32_context_save,
    .restore = riscv32_context_restore,
    .destroy = riscv32_context_destroy,
};
