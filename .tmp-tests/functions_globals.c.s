.data
.globl _g
.p2align 3
_g:
  .long 7
.text
.globl _addg
.p2align 2
_addg:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  sub sp, sp, #16
  mov x9, #4
  sub x10, x29, x9
  str w0, [x10]
  adrp x0, _g@PAGE
  add x0, x0, _g@PAGEOFF
  ldrsw x0, [x0]
  str x0, [sp, #-16]!
  mov x9, #4
  sub x0, x29, x9
  ldrsw x0, [x0]
  ldr x1, [sp], #16
  add x0, x1, x0
  b L.return.addg
  mov x0, #0
L.return.addg:
  add sp, sp, #16
  ldp x29, x30, [sp], #16
  ret
.text
.globl _main
.p2align 2
_main:
  stp x29, x30, [sp, #-16]!
  mov x29, sp
  mov x0, #35
  str x0, [sp, #-16]!
  ldr x0, [sp], #16
  bl _addg
  b L.return.main
  mov x0, #0
L.return.main:
  ldp x29, x30, [sp], #16
  ret
