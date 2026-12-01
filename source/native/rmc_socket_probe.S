.syntax unified
.arch armv7-a
.arm
.global _start
.text
_start:
    mov r0,#1
    mov r1,#1
    mov r2,#0
    movw r7,#281
    svc #0
    cmp r0,#0
    blt fail
    mov r4,r0
    ldr r1,=addr
    mov r2,#13
    movw r7,#283
    svc #0
    cmp r0,#0
    blt fail
    mov r0,#2
    ldr r1,=ready
    ldr r2,=ready_len
    mov r7,#4
    svc #0
again:
    mov r0,r4
    ldr r1,=buf
    mov r2,#512
    mov r7,#3
    svc #0
    cmp r0,#0
    beq done
    blt fail
    mov r5,r0
    ldr r6,=buf
output:
    mov r0,#1
    mov r1,r6
    mov r2,r5
    mov r7,#4
    svc #0
    cmp r0,#0
    ble fail
    add r6,r6,r0
    subs r5,r5,r0
    bne output
    b again
fail:
    mov r0,#2
    ldr r1,=err
    ldr r2,=err_len
    mov r7,#4
    svc #0
    mov r0,#1
    b exit
 done:
    mov r0,#0
 exit:
    mov r7,#1
    svc #0
.ltorg
.section .rodata
addr: .short 1
.asciz "/var/lircd"
ready: .ascii "Connected to /var/lircd; Ctrl+C to stop.\n"
.equ ready_len, .-ready
err: .ascii "RMC probe: socket or I/O error\n"
.equ err_len, .-err
.bss
.balign 4
buf: .space 512
