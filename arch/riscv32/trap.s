	.section .text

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
.endm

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
.endm

	.global trap_entry, trap_start
	.global intr_disable, intr_enable, intr_restore, wait_for_interrupt

trap_entry:
	addi sp, sp, -136
	SAVE_ALL_REGISTERS
	csrr t0, mepc
	sw   t0, 124(sp)
	csrr t0, mstatus
	sw   t0, 128(sp)
	sw   sp, 0(tp)
	mv   a0, tp
	call trap_handler_c
	lw   sp, 0(a0)
	mv   tp, a0
	lw   t0, 124(sp)
	csrw mepc, t0
	lw   t0, 128(sp)
	csrw mstatus, t0
	RESTORE_ALL_REGISTERS
	addi sp, sp, 136
	mret

trap_start:
	lw   sp, 0(a0)
	lw   t0, 124(sp)
	csrw mepc, t0
	lw   t0, 128(sp)
	csrw mstatus, t0
	RESTORE_ALL_REGISTERS
	addi sp, sp, 136
	mret

/* 关中断，返回旧的 mstatus 值（用于 restore） */
intr_disable:
	csrrci a0, mstatus, (1 << 3)
	ret

/* 开中断 */
intr_enable:
	csrsi mstatus, (1 << 3)
	ret

/* 恢复中断状态（接受 intr_disable 的返回值） */
intr_restore:
	csrw mstatus, a0
	ret

/* 等待中断 */
wait_for_interrupt:
	wfi
	ret