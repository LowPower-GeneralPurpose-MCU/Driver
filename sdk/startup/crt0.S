/* Shared reset code for the ROM loader and the SRAM application.
 * Linker scripts define the symbols. fence.i is not used: this core treats
 * it as an illegal instruction. The loader emits a plain fence before the jump.
 */
    .section .text.init, "ax"
    .globl _start
_start:
    csrw    mstatus, zero
    csrw    mie, zero
    la      t0, trap_entry
    csrw    mtvec, t0
    la      sp, __stack_top

    la      a0, __data_lma
    la      a1, __data_start
    la      a2, __data_end
1:
    bgeu    a1, a2, 2f
    lw      t0, 0(a0)
    sw      t0, 0(a1)
    addi    a0, a0, 4
    addi    a1, a1, 4
    j       1b

2:
    la      a1, __bss_start
    la      a2, __bss_end
3:
    bgeu    a1, a2, 4f
    sw      zero, 0(a1)
    addi    a1, a1, 4
    j       3b

4:
    /* C++ global constructors. The linker scripts define both symbols even
     * when the section is empty, so a pure C program skips this loop. */
    la      a0, __init_array_start
    la      a1, __init_array_end
8:
    bgeu    a0, a1, 5f
    lw      t0, 0(a0)
    addi    a0, a0, 4
    jalr    t0
    j       8b
5:
    call    main
6:
    j       6b

    .align  2
    .globl  trap_entry
trap_entry:
    csrr    a0, mcause
    csrr    a1, mepc
    csrr    a2, mtval
    la      sp, __stack_top
    call    soc_trap_report
7:
    j       7b
