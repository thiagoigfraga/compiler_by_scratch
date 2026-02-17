.data
.text
.globl _main
.p2align 2
_main:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  sub sp, sp, #16
  mov x9, #8
  sub x0, x29, x9
  str x0, [sp, #-16]!
  mov x0, #0
  ldr x1, [sp], #16
  str w0, [x1]
  mov x9, #4
  sub x0, x29, x9
  str x0, [sp, #-16]!
  mov x0, #0
  ldr x1, [sp], #16
  str w0, [x1]
L.begin.1:
  mov x9, #8
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #10
  ldr x1, [sp], #16
  cmp x1, x0
  cset w0, le
  uxtw x0, w0
  cmp x0, #0
  beq L.end.1
  mov x9, #4
  sub x0, x29, x9
  str x0, [sp, #-16]!
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x9, #8
  sub x0, x29, x9
  ldrsw x0, [x0]
  ldr x1, [sp], #16
  add x0, x1, x0
  ldr x1, [sp], #16
  str w0, [x1]
  mov x9, #8
  sub x0, x29, x9
  str x0, [sp, #-16]!
  mov x9, #8
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  add x0, x1, x0
  ldr x1, [sp], #16
  str w0, [x1]
  b L.begin.1
L.end.1:
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #55
  ldr x1, [sp], #16
  cmp x1, x0
  cset w0, eq
  uxtw x0, w0
  cmp x0, #0
  beq L.else.2
  mov x0, #55
  b L.return.main
  b L.end.2
L.else.2:
L.end.2:
  mov x0, #0
  b L.return.main
  mov x0, #0
L.return.main:
  add sp, sp, #16
  ldp x29, x30, [sp], #16
  ret
