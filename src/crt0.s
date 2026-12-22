@ Cinderdeep start-up code: ROM header, stacks, data copy, bss clear, IRQ stub.
    .section .crt0,"ax"
    .global _start
    .arm
_start:
    b       rom_start
    .fill   156,1,0             @ logo area (filled by tools/fixheader.py if a logo file is supplied)
    .ascii  "CINDERDEEP  "      @ title, 12 bytes
    .ascii  "CDPE"              @ game code
    .ascii  "01"                @ maker code
    .byte   0x96                @ fixed value
    .byte   0x00                @ main unit code
    .byte   0x00                @ device type
    .fill   7,1,0               @ reserved
    .byte   0x00                @ software version
    .byte   0x00                @ header complement (fixed by tools/fixheader.py)
    .fill   2,1,0               @ reserved
rom_start:
    mov     r0, #0x12           @ IRQ mode
    msr     cpsr_c, r0
    ldr     sp, =__sp_irq
    mov     r0, #0x1f           @ System mode
    msr     cpsr_c, r0
    ldr     sp, =__sp_usr
    @ copy .data (and IWRAM code) from ROM
    ldr     r0, =__data_lma
    ldr     r1, =__data_start
    ldr     r2, =__data_end
1:  cmp     r1, r2
    ldrlo   r3, [r0], #4
    strlo   r3, [r1], #4
    blo     1b
    @ clear IWRAM bss
    ldr     r1, =__bss_start
    ldr     r2, =__bss_end
    mov     r3, #0
2:  cmp     r1, r2
    strlo   r3, [r1], #4
    blo     2b
    @ clear EWRAM bss
    ldr     r1, =__ewram_start
    ldr     r2, =__ewram_end
3:  cmp     r1, r2
    strlo   r3, [r1], #4
    blo     3b
    @ install IRQ handler
    ldr     r0, =0x03007FFC
    ldr     r1, =irq_handler
    str     r1, [r0]
    ldr     r3, =main
    mov     lr, pc
    bx      r3
4:  b       4b

    .section .iwram,"ax"
    .arm
    .align 2
    .global irq_handler
irq_handler:
    mov     r0, #0x04000000
    ldr     r1, [r0, #0x200]        @ IE (low) | IF (high)
    and     r1, r1, r1, lsr #16     @ IE & IF
    add     r3, r0, #0x200
    strh    r1, [r3, #2]            @ acknowledge IF
    ldrh    r2, [r0, #-8]           @ BIOS IF mirror at 0x03007FF8
    orr     r2, r2, r1
    strh    r2, [r0, #-8]
    bx      lr
    .pool
