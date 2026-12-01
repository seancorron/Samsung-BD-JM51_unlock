.syntax unified
.arm
.global _start
.type _start,%function
_start:
 mov r11,#0
 mov lr,#0
 ldr r1,[sp],#4
 mov r2,sp
 push {r2}
 push {r0}
 ldr r12,=empty
 push {r12}
 ldr r0,=main
 ldr r3,=empty
 bl __libc_start_main
 bl abort
empty:
 bx lr
.section .note.GNU-stack,"",%progbits
