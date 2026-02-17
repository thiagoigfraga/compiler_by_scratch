#include "sema.h"

#include <string.h>

static Program *g_prog;

static Obj *find_function(const char *name) {
  for (Obj *fn = g_prog->functions; fn; fn = fn->next) {
    if (strcmp(fn->name, name) == 0) {
      return fn;
    }
  }
  return NULL;
}

static bool is_lvalue(Node *node) {
  if (!node) {
    return false;
  }
  switch (node->kind) {
  case ND_VAR:
  case ND_DEREF:
    return true;
  default:
    return false;
  }
}

static Type *decay_type(Type *t) {
  if (t && t->kind == TY_ARRAY) {
    return type_ptr(t->base);
  }
  return t;
}

static void ensure_scalar(Node *node, const char *what) {
  Type *t = decay_type(node->type);
  if (!type_is_integer(t) && !type_is_pointer(t)) {
    error_at(node->tok, "%s requires integer or pointer", what);
  }
}

static void add_type(Node *node) {
  if (!node || node->type) {
    return;
  }

  add_type(node->lhs);
  add_type(node->rhs);
  add_type(node->cond);
  add_type(node->then);
  add_type(node->els);
  add_type(node->init);
  add_type(node->inc);

  for (int i = 0; i < node->body.len; i++) {
    add_type(node->body.items[i]);
  }
  for (int i = 0; i < node->args.len; i++) {
    add_type(node->args.items[i]);
  }
  add_type(node->init_expr);

  Type *lt = node->lhs ? decay_type(node->lhs->type) : NULL;
  Type *rt = node->rhs ? decay_type(node->rhs->type) : NULL;

  switch (node->kind) {
  case ND_NUM:
    node->type = type_int();
    return;
  case ND_VAR:
    node->type = node->var->type;
    return;
  case ND_NEG:
  case ND_NOT:
    if (!type_is_integer(lt)) {
      error_at(node->tok, "unary operator requires int");
    }
    node->type = type_int();
    return;
  case ND_ADDR:
    if (!is_lvalue(node->lhs)) {
      error_at(node->tok, "address-of operand is not an lvalue");
    }
    node->type = type_ptr(node->lhs->type);
    return;
  case ND_DEREF:
    if (!lt || (lt->kind != TY_PTR && lt->kind != TY_ARRAY)) {
      error_at(node->tok, "cannot dereference non-pointer type");
    }
    node->type = lt->base;
    return;
  case ND_ASSIGN:
    if (!is_lvalue(node->lhs)) {
      error_at(node->tok, "left side of assignment is not assignable");
    }
    if (node->lhs->type->kind == TY_ARRAY) {
      error_at(node->tok, "cannot assign to array");
    }
    if (!type_equal(decay_type(node->lhs->type), rt)) {
      if (!(type_is_pointer(decay_type(node->lhs->type)) && type_is_integer(rt)) &&
          !(type_is_integer(decay_type(node->lhs->type)) && type_is_pointer(rt))) {
        error_at(node->tok, "incompatible types in assignment (%s = %s)",
                 type_name(decay_type(node->lhs->type)), type_name(rt));
      }
    }
    node->type = node->lhs->type;
    return;
  case ND_ADD:
    if (type_is_integer(lt) && type_is_integer(rt)) {
      node->type = type_int();
      return;
    }
    if (type_is_pointer(lt) && type_is_integer(rt)) {
      node->type = lt;
      return;
    }
    if (type_is_integer(lt) && type_is_pointer(rt)) {
      node->type = rt;
      return;
    }
    error_at(node->tok, "invalid operands for + (%s, %s)", type_name(lt), type_name(rt));
  case ND_SUB:
    if (type_is_integer(lt) && type_is_integer(rt)) {
      node->type = type_int();
      return;
    }
    if (type_is_pointer(lt) && type_is_integer(rt)) {
      node->type = lt;
      return;
    }
    if (type_is_pointer(lt) && type_is_pointer(rt)) {
      node->type = type_int();
      return;
    }
    error_at(node->tok, "invalid operands for - (%s, %s)", type_name(lt), type_name(rt));
  case ND_MUL:
  case ND_DIV:
  case ND_MOD:
    if (!type_is_integer(lt) || !type_is_integer(rt)) {
      error_at(node->tok, "arithmetic operator requires int operands");
    }
    node->type = type_int();
    return;
  case ND_EQ:
  case ND_NE:
    ensure_scalar(node->lhs, "comparison");
    ensure_scalar(node->rhs, "comparison");
    node->type = type_int();
    return;
  case ND_LT:
  case ND_LE:
    ensure_scalar(node->lhs, "relational comparison");
    ensure_scalar(node->rhs, "relational comparison");
    node->type = type_int();
    return;
  case ND_LOGAND:
  case ND_LOGOR:
    ensure_scalar(node->lhs, "logical operator");
    ensure_scalar(node->rhs, "logical operator");
    node->type = type_int();
    return;
  case ND_FUNCALL: {
    Obj *fn = find_function(node->func_name);
    if (!fn) {
      error_at(node->tok, "call to unknown function '%s'", node->func_name);
    }
    Type *fn_ty = fn->type;
    if (!fn_ty || fn_ty->kind != TY_FUNC) {
      error_at(node->tok, "'%s' is not a function", node->func_name);
    }
    if (node->args.len != fn_ty->param_count) {
      error_at(node->tok, "function '%s' expects %d args, got %d", node->func_name,
               fn_ty->param_count, node->args.len);
    }
    for (int i = 0; i < node->args.len && i < fn_ty->param_count; i++) {
      Type *arg_ty = decay_type(node->args.items[i]->type);
      Type *param_ty = decay_type(fn_ty->params[i]);
      if (!type_equal(arg_ty, param_ty) && !(type_is_pointer(param_ty) && type_is_integer(arg_ty))) {
        error_at(node->tok, "argument %d type mismatch for '%s' (%s vs %s)", i + 1,
                 node->func_name, type_name(arg_ty), type_name(param_ty));
      }
    }
    node->type = fn_ty->base;
    return;
  }
  case ND_VAR_DECL:
    if (node->init_expr) {
      Type *lhs_t = decay_type(node->var->type);
      Type *rhs_t = decay_type(node->init_expr->type);
      if (!type_equal(lhs_t, rhs_t) && !(type_is_pointer(lhs_t) && type_is_integer(rhs_t))) {
        error_at(node->tok, "initializer type mismatch for '%s' (%s vs %s)", node->var->name,
                 type_name(lhs_t), type_name(rhs_t));
      }
    }
    node->type = node->var->type;
    return;
  case ND_RETURN:
  case ND_EXPR_STMT:
  case ND_BLOCK:
  case ND_IF:
  case ND_WHILE:
  case ND_FOR:
    node->type = type_int();
    return;
  }

  error_at(node->tok, "internal: unhandled node in sema");
}

static void assign_local_offsets(Obj *fn) {
  int offset = 0;
  for (Obj *var = fn->locals; var; var = var->next) {
    offset += var->type->size;
    offset = align_to(offset, var->type->align);
    var->offset = offset;
  }
  fn->stack_size = align_to(offset, 16);
}

void sema_analyze_program(Program *prog) {
  g_prog = prog;

  for (Obj *fn = prog->functions; fn; fn = fn->next) {
    if (!fn->body) {
      continue;
    }
    add_type(fn->body);
    assign_local_offsets(fn);
  }
}

