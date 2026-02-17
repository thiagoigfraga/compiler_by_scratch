#include "codegen_arm64.h"

#include <stdarg.h>
#include <string.h>

static FILE *g_out;
static int g_labelseq;
static const Obj *g_cur_fn;

static Type *decay_type(Type *t) {
  if (t && t->kind == TY_ARRAY) {
    return type_ptr(t->base);
  }
  return t;
}

static void emit(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(g_out, fmt, ap);
  va_end(ap);
}

static void push_x0(void) { emit("  str x0, [sp, #-16]!\n"); }

static void pop_to(const char *reg) { emit("  ldr %s, [sp], #16\n", reg); }

static void load(Type *ty) {
  ty = decay_type(ty);
  if (!ty || ty->kind == TY_ARRAY) {
    return;
  }
  if (ty->size == 4) {
    emit("  ldrsw x0, [x0]\n");
    return;
  }
  if (ty->size == 8) {
    emit("  ldr x0, [x0]\n");
    return;
  }
  fatal("unsupported load size %d", ty->size);
}

static void store(Type *ty) {
  ty = decay_type(ty);
  if (ty->size == 4) {
    emit("  str w0, [x1]\n");
    return;
  }
  if (ty->size == 8) {
    emit("  str x0, [x1]\n");
    return;
  }
  fatal("unsupported store size %d", ty->size);
}

static void gen_var_addr(const Obj *var) {
  if (var->is_local) {
    emit("  mov x9, #%d\n", var->offset);
    emit("  sub x0, x29, x9\n");
    return;
  }
  emit("  adrp x0, _%s@PAGE\n", var->name);
  emit("  add x0, x0, _%s@PAGEOFF\n", var->name);
}

static void gen_addr(Node *node);
static void gen_expr(Node *node);
static void gen_stmt(Node *node);

static void gen_addr(Node *node) {
  switch (node->kind) {
  case ND_VAR:
    gen_var_addr(node->var);
    return;
  case ND_DEREF:
    gen_expr(node->lhs);
    return;
  default:
    error_at(node->tok, "not an lvalue");
  }
}

static void scale_register(const char *reg, int scale) {
  if (scale == 1) {
    return;
  }
  emit("  mov x2, #%d\n", scale);
  emit("  mul %s, %s, x2\n", reg, reg);
}

static void gen_binary(Node *node) {
  gen_expr(node->lhs);
  push_x0();
  gen_expr(node->rhs);
  pop_to("x1");

  Type *lt = decay_type(node->lhs->type);
  Type *rt = decay_type(node->rhs->type);

  switch (node->kind) {
  case ND_ADD:
    if (type_is_pointer(lt) && type_is_integer(rt)) {
      scale_register("x0", lt->base->size);
      emit("  add x0, x1, x0\n");
    } else if (type_is_integer(lt) && type_is_pointer(rt)) {
      scale_register("x1", rt->base->size);
      emit("  add x0, x1, x0\n");
    } else {
      emit("  add x0, x1, x0\n");
    }
    return;
  case ND_SUB:
    if (type_is_pointer(lt) && type_is_integer(rt)) {
      scale_register("x0", lt->base->size);
      emit("  sub x0, x1, x0\n");
    } else if (type_is_pointer(lt) && type_is_pointer(rt)) {
      emit("  sub x0, x1, x0\n");
      emit("  mov x2, #%d\n", lt->base->size);
      emit("  sdiv x0, x0, x2\n");
    } else {
      emit("  sub x0, x1, x0\n");
    }
    return;
  case ND_MUL:
    emit("  mul x0, x1, x0\n");
    return;
  case ND_DIV:
    emit("  sdiv x0, x1, x0\n");
    return;
  case ND_MOD:
    emit("  sdiv x2, x1, x0\n");
    emit("  msub x0, x2, x0, x1\n");
    return;
  case ND_EQ:
    emit("  cmp x1, x0\n");
    emit("  cset w0, eq\n");
    emit("  uxtw x0, w0\n");
    return;
  case ND_NE:
    emit("  cmp x1, x0\n");
    emit("  cset w0, ne\n");
    emit("  uxtw x0, w0\n");
    return;
  case ND_LT:
    emit("  cmp x1, x0\n");
    emit("  cset w0, lt\n");
    emit("  uxtw x0, w0\n");
    return;
  case ND_LE:
    emit("  cmp x1, x0\n");
    emit("  cset w0, le\n");
    emit("  uxtw x0, w0\n");
    return;
  default:
    break;
  }

  fatal("internal: unsupported binary op");
}

static void gen_expr(Node *node) {
  switch (node->kind) {
  case ND_NUM:
    emit("  mov x0, #%ld\n", node->val);
    return;
  case ND_VAR:
    gen_addr(node);
    if (node->type->kind != TY_ARRAY) {
      load(node->type);
    }
    return;
  case ND_ASSIGN:
    gen_addr(node->lhs);
    push_x0();
    gen_expr(node->rhs);
    pop_to("x1");
    store(node->lhs->type);
    return;
  case ND_NEG:
    gen_expr(node->lhs);
    emit("  neg x0, x0\n");
    return;
  case ND_NOT:
    gen_expr(node->lhs);
    emit("  cmp x0, #0\n");
    emit("  cset w0, eq\n");
    emit("  uxtw x0, w0\n");
    return;
  case ND_ADDR:
    gen_addr(node->lhs);
    return;
  case ND_DEREF:
    gen_expr(node->lhs);
    if (node->type->kind != TY_ARRAY) {
      load(node->type);
    }
    return;
  case ND_ADD:
  case ND_SUB:
  case ND_MUL:
  case ND_DIV:
  case ND_MOD:
  case ND_EQ:
  case ND_NE:
  case ND_LT:
  case ND_LE:
    gen_binary(node);
    return;
  case ND_LOGAND: {
    int id = g_labelseq++;
    gen_expr(node->lhs);
    emit("  cmp x0, #0\n");
    emit("  beq L.false.%d\n", id);
    gen_expr(node->rhs);
    emit("  cmp x0, #0\n");
    emit("  cset w0, ne\n");
    emit("  uxtw x0, w0\n");
    emit("  b L.end.%d\n", id);
    emit("L.false.%d:\n", id);
    emit("  mov x0, #0\n");
    emit("L.end.%d:\n", id);
    return;
  }
  case ND_LOGOR: {
    int id = g_labelseq++;
    gen_expr(node->lhs);
    emit("  cmp x0, #0\n");
    emit("  bne L.true.%d\n", id);
    gen_expr(node->rhs);
    emit("  cmp x0, #0\n");
    emit("  cset w0, ne\n");
    emit("  uxtw x0, w0\n");
    emit("  b L.end.%d\n", id);
    emit("L.true.%d:\n", id);
    emit("  mov x0, #1\n");
    emit("L.end.%d:\n", id);
    return;
  }
  case ND_FUNCALL: {
    if (node->args.len > 8) {
      error_at(node->tok, "calls with more than 8 arguments are not supported");
    }

    for (int i = 0; i < node->args.len; i++) {
      gen_expr(node->args.items[i]);
      push_x0();
    }
    for (int i = node->args.len - 1; i >= 0; i--) {
      emit("  ldr x%d, [sp], #16\n", i);
    }

    emit("  bl _%s\n", node->func_name);
    return;
  }
  default:
    error_at(node->tok, "internal: unsupported expression node in codegen");
  }
}

static void gen_stmt(Node *node) {
  switch (node->kind) {
  case ND_RETURN:
    gen_expr(node->lhs);
    emit("  b L.return.%s\n", g_cur_fn->name);
    return;
  case ND_EXPR_STMT:
    if (node->lhs) {
      gen_expr(node->lhs);
    }
    return;
  case ND_BLOCK:
    for (int i = 0; i < node->body.len; i++) {
      gen_stmt(node->body.items[i]);
    }
    return;
  case ND_VAR_DECL:
    if (node->init_expr) {
      gen_var_addr(node->var);
      push_x0();
      gen_expr(node->init_expr);
      pop_to("x1");
      store(node->var->type);
    }
    return;
  case ND_IF: {
    int id = g_labelseq++;
    gen_expr(node->cond);
    emit("  cmp x0, #0\n");
    emit("  beq L.else.%d\n", id);
    gen_stmt(node->then);
    emit("  b L.end.%d\n", id);
    emit("L.else.%d:\n", id);
    if (node->els) {
      gen_stmt(node->els);
    }
    emit("L.end.%d:\n", id);
    return;
  }
  case ND_WHILE: {
    int id = g_labelseq++;
    emit("L.begin.%d:\n", id);
    gen_expr(node->cond);
    emit("  cmp x0, #0\n");
    emit("  beq L.end.%d\n", id);
    gen_stmt(node->then);
    emit("  b L.begin.%d\n", id);
    emit("L.end.%d:\n", id);
    return;
  }
  case ND_FOR: {
    int id = g_labelseq++;
    if (node->init) {
      gen_stmt(node->init);
    }
    emit("L.begin.%d:\n", id);
    if (node->cond) {
      gen_expr(node->cond);
      emit("  cmp x0, #0\n");
      emit("  beq L.end.%d\n", id);
    }
    gen_stmt(node->then);
    if (node->inc) {
      gen_expr(node->inc);
    }
    emit("  b L.begin.%d\n", id);
    emit("L.end.%d:\n", id);
    return;
  }
  default:
    error_at(node->tok, "internal: unsupported statement node in codegen");
  }
}

static void emit_globals(const Program *prog) {
  emit(".data\n");
  for (Obj *g = prog->globals; g; g = g->next) {
    emit(".globl _%s\n", g->name);
    emit(".p2align 3\n");
    emit("_%s:\n", g->name);
    if (g->init) {
      if (g->type->size == 4) {
        emit("  .long %ld\n", g->init->val);
      } else {
        emit("  .quad %ld\n", g->init->val);
      }
    } else {
      emit("  .zero %d\n", g->type->size);
    }
  }
}

static void emit_function(Obj *fn) {
  if (!fn->body) {
    return;
  }

  g_cur_fn = fn;

  emit(".text\n");
  emit(".globl _%s\n", fn->name);
  emit(".p2align 2\n");
  emit("_%s:\n", fn->name);

  emit("  stp x29, x30, [sp, #-16]!\n");
  emit("  mov x29, sp\n");
  if (fn->stack_size > 0) {
    emit("  sub sp, sp, #%d\n", fn->stack_size);
  }

  for (int i = 0; i < fn->param_count && i < 8; i++) {
    Obj *p = fn->params[i];
    emit("  mov x9, #%d\n", p->offset);
    emit("  sub x10, x29, x9\n");
    if (p->type->size == 4) {
      emit("  str w%d, [x10]\n", i);
    } else {
      emit("  str x%d, [x10]\n", i);
    }
  }

  gen_stmt(fn->body);

  emit("  mov x0, #0\n");
  emit("L.return.%s:\n", fn->name);
  if (fn->stack_size > 0) {
    emit("  add sp, sp, #%d\n", fn->stack_size);
  }
  emit("  ldp x29, x30, [sp], #16\n");
  emit("  ret\n");
}

void codegen_arm64(const Program *prog, FILE *out) {
  g_out = out;
  g_labelseq = 1;
  g_cur_fn = NULL;

  emit_globals(prog);

  for (Obj *fn = prog->functions; fn; fn = fn->next) {
    emit_function(fn);
  }
}
