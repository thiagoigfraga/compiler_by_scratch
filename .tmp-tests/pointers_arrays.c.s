.data
.text
.globl _main
.p2align 2
_main:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  sub sp, sp, #32
  mov x9, #8
  sub x0, x29, x9
  str x0, [sp, #-16]!
  mov x9, #24
  sub x0, x29, x9
  ldr x1, [sp], #16
  str x0, [x1]
  mov x9, #8
  sub x0, x29, x9
  ldr x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #0
  ldr x1, [sp], #16
  mov x2, #4
  mul x0, x0, x2
  add x0, x1, x0
  str x0, [sp, #-16]!
  mov x0, #10
  ldr x1, [sp], #16
  str w0, [x1]
  mov x9, #8
  sub x0, x29, x9
  ldr x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  mov x2, #4
  mul x0, x0, x2
  add x0, x1, x0
  str x0, [sp, #-16]!
  mov x0, #20
  ldr x1, [sp], #16
  str w0, [x1]
  mov x9, #8
  sub x0, x29, x9
  ldr x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #2
  ldr x1, [sp], #16
  mov x2, #4
  mul x0, x0, x2
  add x0, x1, x0
  str x0, [sp, #-16]!
  mov x0, #30
  ldr x1, [sp], #16
  str w0, [x1]
  mov x9, #8
  sub x0, x29, x9
  ldr x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #3
  ldr x1, [sp], #16
  mov x2, #4
  mul x0, x0, x2
  add x0, x1, x0
  str x0, [sp, #-16]!
  mov x0, #40
  ldr x1, [sp], #16
  str w0, [x1]
  mov x9, #8
  sub x0, x29, x9
  ldr x0, [x0]
  str x0, [sp, #-16]!
  mov x0, #2
  ldr x1, [sp], #16
  mov x2, #4
  mul x0, x0, x2
  add x0, x1, x0
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x9, #24
  sub x0, x29, x9
  str x0, [sp, #-16]!
  mov x0, #1
  ldr x1, [sp], #16
  mov x2, #4
  mul x0, x0, x2
  add x0, x1, x0
  ldrsw x0, [x0]
  ldr x1, [sp], #16
  add x0, x1, x0
  b L.return.main
  mov x0, #0
L.return.main:
  add sp, sp, #32
  ldp x29, x30, [sp], #16
  ret
