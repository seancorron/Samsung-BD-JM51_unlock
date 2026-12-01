.syntax unified
.thumb
.text
.global notify
.thumb_func
notify:
 push {r4,r5,lr}
 sub sp,#0x10c
 movs r1,#0
 movs r2,#0x6c
 add r0,sp,#0x9c
 blx fn_a1e354
 add r4,sp,#0x38
 mov r0,r4
 movs r1,#0
 movs r2,#0x64
 blx fn_a1e354
 bl fn_142f95
 ldr r0,=0x0107ee34
 ldr r3,[r0]
 cbnz r3,1f
 blx fn_930d40
1: movs r0,#1
 bl fn_154a2d
 movs r0,#1
 movs r1,#0x40
 bl fn_1542c5
 adr r0,message
 mov r1,r4
 movs r2,#24
 blx fn_8c3ab8
 str r4,[sp,#0x9c]
 movs r3,#0x12
 str r3,[sp,#0xb4]
 ldr r4,=0x0107e8e8
 ldrh r0,[r4,#0x18]
 movs r1,#2
 bl fn_6fa01
 str r0,[sp,#0xbc]
 ldr r3,=0x14ed95
 str r3,[sp,#0xcc]
 str r3,[sp,#0xe4]
 str r3,[sp,#0xe0]
 str r3,[sp,#0xdc]
 movs r3,#0x19
 str r3,[sp,#0x104]
 .global timeout_insn
timeout_insn:
 movw r2,#2000
 str r2,[sp,#0xe8]
 ldr r0,[r4,#0x2c0]
 add r1,sp,#0x9c
 bl fn_178831
 movs r0,#0
 add sp,#0x10c
 pop {r4,r5,pc}
 .balign 4
.global message
message: .ascii "    RMC command received"
 .byte 0
 .balign 4
 .ltorg
