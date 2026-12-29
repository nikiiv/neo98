/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Boot drive A writes one CD block to C. A new VM boots C and compares
   the four persisted IDE sectors against a fresh read of that same CD. */
.code16
.text
    cli
    xorw %ax, %ax
    movw %ax, %ss
    movw $0x7c00, %sp
    movw %ax, %es
    movw %ax, %ds
    sti
    cld
    movb %dl, 0x0500
    movw $0x7c00 + (packet - .text), %si
    movb $0xe0, %dl
    movb $0x42, %ah
    int $0x13
    jc error
    cmpl $0x3839454e, 0x0600
    jne error

    movw $2, %cx
    movw $0x0080, %dx
    cmpb $0x80, 0x0500
    je second
    cmpb $0, 0x0500
    jne error
    movw $0x0600, %bx
    movw $0x0304, %ax
    int $0x13
    jc error
    movw $0x7c00 + (first_msg - .text), %si
    jmp report
second:
    movw $0x0e00, %bx
    movw $0x0204, %ax
    int $0x13
    jc error
    movw $0x0600, %si
    movw $0x0e00, %di
    movw $1024, %cx
    repe cmpsw
    jne error
    movw $0x7c00 + (second_msg - .text), %si
    jmp report
error:
    movw $0x7c00 + (error_msg - .text), %si
report:
    movw $0x3f8, %dx
send:
    lodsb
    testb %al, %al
    jz reset
    outb %al, %dx
    jmp send
reset:
    movw $0x64, %dx
    movb $0xfe, %al
    outb %al, %dx
    hlt
    jmp reset
.balign 4
packet:
    .byte 16, 0
    .word 1, 0x0600, 0
    .quad 21
first_msg:  .asciz "NEO98_PROBE_FLOPPY_CD_WRITE\r\n"
second_msg: .asciz "NEO98_PROBE_IDE_CD_READ\r\n"
error_msg:  .asciz "NEO98_PROBE_FAIL\r\n"
.org 510
.word 0xaa55
