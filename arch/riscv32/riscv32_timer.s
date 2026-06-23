    .section .text.enter
    .global __timer_init, __trap_vector, __enable_irq, __disable_irq, __trap_start, __trap_vector, trap_handler

.macro RESTORE_ALL_REGISTERS
    lw ra, 0(sp)
    lw t0, 4(sp)
    lw t1, 8(sp)
    lw t2, 12(sp)
    lw t3, 16(sp)
    lw t4, 20(sp)
    lw t5, 24(sp)
    lw t6, 28(sp)
    lw a0, 32(sp)
    lw a1, 36(sp)
    lw a2, 40(sp)
    lw a3, 44(sp)
    lw a4, 48(sp)
    lw a5, 52(sp)
    lw a6, 56(sp)
    lw a7, 60(sp)
    lw s0, 64(sp)
    lw s1, 68(sp)
    lw s2, 72(sp)
    lw s3, 76(sp)
    lw s4, 80(sp)
    lw s5, 84(sp)
    lw s6, 88(sp)
    lw s7, 92(sp)
    lw s8, 96(sp)
    lw s9, 100(sp)
    lw s10, 104(sp)
    lw s11, 108(sp)
    lw gp,  112(sp)
    lw tp,  116(sp)
    lw sp,  120(sp)
    lw t0,  124(sp)
    csrw mepc,t0
.endm

.macro SAVE_ALL_REGISTERS
    sw ra, 0(sp)
    sw t0, 4(sp)
    sw t1, 8(sp)
    sw t2, 12(sp)
    sw t3, 16(sp)
    sw t4, 20(sp)
    sw t5, 24(sp)
    sw t6, 28(sp)
    sw a0, 32(sp)
    sw a1, 36(sp)
    sw a2, 40(sp)
    sw a3, 44(sp)
    sw a4, 48(sp)
    sw a5, 52(sp)
    sw a6, 56(sp)
    sw a7, 60(sp)
    sw s0, 64(sp)
    sw s1, 68(sp)
    sw s2, 72(sp)
    sw s3, 76(sp)
    sw s4, 80(sp)
    sw s5, 84(sp)
    sw s6, 88(sp)
    sw s7, 92(sp)
    sw s8, 96(sp)
    sw s9, 100(sp)
    sw s10, 104(sp)
    sw s11, 108(sp)
    sw gp,  112(sp)
    sw tp,  116(sp)
    sw sp,  120(sp)
    csrr t0,mepc
    sw t0, 124(sp)    /*对于中断而言需要保存这个寄存器，它保存的是进入中断前pc指针指向的位置，与mret函数配合使用*/
.endm

__enable_irq:
    li a0, 0x8             /* a0 = 0x8   (= MIE,  bit 3)              */
    csrs mstatus, a0       /* mstatus.MIE 置 1，使能全局中断            */
    ret

__disable_irq:
    li a0, 0
    csrs mstatus, a0
    ret

__trap_vector:
    addi sp, sp, -132
    SAVE_ALL_REGISTERS  /* 保存上下文到栈顶 */
    mv a0, sp
    call trap_handler   /* 返回新任务的 save frame 基址 (a0) */
    mv sp, a0           /* 切换 sp 到新任务的 save frame，在riscv32中返回值同样保存在a0中 */
    RESTORE_ALL_REGISTERS
    addi sp, sp, 132
    mret
