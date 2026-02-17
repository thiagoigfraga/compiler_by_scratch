.data
.text
.globl _main
.p2align 2
_main:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  mov x0, #2
  str x0, [sp, #-16]!
  mov x0, #3
  str x0, [sp, #-16]!
  mov x0, #4
  ldr x1, [sp], #16
  mul x0, x1, x0
  ldr x1, [sp], #16
  add x0, x1, x0
  str x0, [sp, #-16]!
  mov x0, #5
  ldr x1, [sp], #16
  sub x0, x1, x0
  b L.return.main
  mov x0, #0
L.return.main:
  ldp x29, x30, [sp], #16
  ret
