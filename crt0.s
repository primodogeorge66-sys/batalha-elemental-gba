.arm
.global _start
_start:
    b start_rom
    .fill 156, 1, 0
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    .byte 0x00, 0x00, 0x00, 0x00
    .ascii "BATALHAELEM "
    .ascii "BELE"
    .ascii "00"
    .byte 0x96
    .byte 0x00
    .fill 7, 1, 0
    .byte 0x00
    .byte 0x00
    .byte 0x00, 0x00
start_rom:
    mov r0, #0x12
    msr cpsr, r0
    ldr sp, =0x03007FA0
    mov r0, #0x1F
    msr cpsr, r0
    ldr sp, =0x03007F00
    ldr r0, =main
    bx r0
