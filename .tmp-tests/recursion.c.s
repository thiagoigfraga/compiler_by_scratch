.data
.text
.globl _fib
.p2align 2
_fib:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  sub sp, sp, #16
  mov x9, #4
  sub x10, x29, x9
  str w0, [x10]
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  cmp x1, x0
  cset w0, le
  uxtw x0, w0
  cmp x0, #0
  beq L.else.1
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  b L.return.fib
  b L.end.1
L.else.1:
L.end.1:
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  sub x0, x1, x0
  str x0, [sp, #-16]!
  ldr x0, [sp], #16
  bl _fib
  str x0, [sp, #-16]!
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #2
  ldr x1, [sp], #16
  sub x0, x1, x0
  str x0, [sp, #-16]!
  ldr x0, [sp], #16
  bl _fib
  ldr x1, [sp], #16
  add x0, x1, x0
  b L.return.fib
  mov x0, #0
L.return.fib:
  add sp, sp, #16
  ldp x29, x30, [sp], #16
  ret
.text
.globl _fact
.p2align 2
_fact:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  sub sp, sp, #16
  mov x9, #4
  sub x10, x29, x9
  str w0, [x10]
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  cmp x1, x0
  cset w0, le
  uxtw x0, w0
  cmp x0, #0
  beq L.else.2
  mov x0, #1
  b L.return.fact
  b L.end.2
L.else.2:
L.end.2:
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  sub x0, x1, x0
  str x0, [sp, #-16]!
  ldr x0, [sp], #16
  bl _fact
  ldr x1, [sp], #16
  mul x0, x1, x0
  b L.return.fact
  mov x0, #0
L.return.fact:
  add sp, sp, #16
  ldp x29, x30, [sp], #16
  ret
.text
.globl _main
.p2align 2
_main:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  mov x0, #8
  str x0, [sp, #-16]!
  ldr x0, [sp], #16
  bl _fib
  str x0, [sp, #-16]!
  mov x0, #5
  str x0, [sp, #-16]!
  ldr x0, [sp], #16
  bl _fact
  ldr x1, [sp], #16
  add x0, x1, x0
  b L.return.main
  mov x0, #0
L.return.main:
  ldp x29, x30, [sp], #16
  ret
