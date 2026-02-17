#include "ast.h"

#include <stdlib.h>
#include <string.h>

static const char *node_kind_name(NodeKind kind) {
  switch (kind) {
  case ND_NUM:
    return "Num";
  case ND_VAR:
    return "Var";
  case ND_ASSIGN:
    return "Assign";
  case ND_ADD:
    return "Add";
  case ND_SUB:
    return "Sub";
  case ND_MUL:
    return "Mul";
  case ND_DIV:
    return "Div";
  case ND_MOD:
    return "Mod";
  case ND_EQ:
    return "Eq";
  case ND_NE:
    return "Ne";
  case ND_LT:
    return "Lt";
  case ND_LE:
    return "Le";
  case ND_LOGAND:
    return "LogAnd";
  case ND_LOGOR:
    return "LogOr";
  case ND_NEG:
    return "Neg";
  case ND_NOT:
    return "Not";
  case ND_ADDR:
    return "Addr";
  case ND_DEREF:
    return "Deref";
  case ND_RETURN:
    return "Return";
  case ND_EXPR_STMT:
    return "ExprStmt";
  case ND_BLOCK:
    return "Block";
  case ND_IF:
    return "If";
  case ND_WHILE:
    return "While";
  case ND_FOR:
    return "For";
  case ND_FUNCALL:
    return "Call";
  case ND_VAR_DECL:
    return "VarDecl";
  }
  return "Unknown";
}

Node *new_node(NodeKind kind, Token *tok) {
  Node *node = xcalloc(1, sizeof(*node));
  node->kind = kind;
  node->tok = tok;
  return node;
}

Node *new_binary(NodeKind kind, Node *lhs, Node *rhs, Token *tok) {
  Node *node = new_node(kind, tok);
  node->lhs = lhs;
  node->rhs = rhs;
  return node;
}

Node *new_unary(NodeKind kind, Node *expr, Token *tok) {
  Node *node = new_node(kind, tok);
  node->lhs = expr;
  return node;
}

Node *new_num(long val, Token *tok) {
  Node *node = new_node(ND_NUM, tok);
  node->val = val;
  return node;
}

void nodelist_push(NodeList *list, Node *node) {
  if (list->len == list->cap) {
    list->cap = list->cap ? list->cap * 2 : 8;
    list->items = realloc(list->items, sizeof(*list->items) * (size_t)list->cap);
    if (!list->items) {
      fatal("out of memory");
    }
  }
  list->items[list->len++] = node;
}

Obj *obj_new_var(const char *name, Type *type, bool is_local) {
  Obj *obj = xcalloc(1, sizeof(*obj));
  obj->kind = OBJ_VAR;
  obj->name = xstrdup(name);
  obj->type = type;
  obj->is_local = is_local;
  return obj;
}

Obj *obj_new_func(const char *name, Type *type) {
  Obj *obj = xcalloc(1, sizeof(*obj));
  obj->kind = OBJ_FUNC;
  obj->name = xstrdup(name);
  obj->type = type;
  obj->is_definition = true;
  return obj;
}

void obj_list_push(Obj **head, Obj *obj) {
  if (!*head) {
    *head = obj;
    return;
  }
  Obj *cur = *head;
  while (cur->next) {
    cur = cur->next;
  }
  cur->next = obj;
}

static void print_indent(FILE *out, int depth) {
  for (int i = 0; i < depth; i++) {
    fputs("  ", out);
  }
}

static void dump_node(const Node *node, FILE *out, int depth) {
  if (!node) {
    print_indent(out, depth);
    fputs("(null)\n", out);
    return;
  }

  print_indent(out, depth);
  fprintf(out, "%s", node_kind_name(node->kind));
  if (node->kind == ND_NUM) {
    fprintf(out, "(%ld)", node->val);
  } else if (node->kind == ND_VAR || node->kind == ND_VAR_DECL) {
    fprintf(out, "(%s)", node->var ? node->var->name : "?");
  } else if (node->kind == ND_FUNCALL) {
    fprintf(out, "(%s)", node->func_name ? node->func_name : "?");
  }
  fputc('\n', out);

  switch (node->kind) {
  case ND_NUM:
  case ND_VAR:
    return;
  case ND_RETURN:
  case ND_EXPR_STMT:
  case ND_NEG:
  case ND_NOT:
  case ND_ADDR:
  case ND_DEREF:
    dump_node(node->lhs, out, depth + 1);
    return;
  case ND_VAR_DECL:
    if (node->init_expr) {
      dump_node(node->init_expr, out, depth + 1);
    }
    return;
  case ND_BLOCK:
    for (int i = 0; i < node->body.len; i++) {
      dump_node(node->body.items[i], out, depth + 1);
    }
    return;
  case ND_IF:
    dump_node(node->cond, out, depth + 1);
    dump_node(node->then, out, depth + 1);
    if (node->els) {
      dump_node(node->els, out, depth + 1);
    }
    return;
  case ND_WHILE:
    dump_node(node->cond, out, depth + 1);
    dump_node(node->then, out, depth + 1);
    return;
  case ND_FOR:
    if (node->init) {
      dump_node(node->init, out, depth + 1);
    }
    if (node->cond) {
      dump_node(node->cond, out, depth + 1);
    }
    if (node->inc) {
      dump_node(node->inc, out, depth + 1);
    }
    dump_node(node->then, out, depth + 1);
    return;
  case ND_FUNCALL:
    for (int i = 0; i < node->args.len; i++) {
      dump_node(node->args.items[i], out, depth + 1);
    }
    return;
  default:
    dump_node(node->lhs, out, depth + 1);
    dump_node(node->rhs, out, depth + 1);
    return;
  }
}

void dump_ast_program(const Program *prog, FILE *out) {
  for (Obj *fn = prog->functions; fn; fn = fn->next) {
    fprintf(out, "Function %s\n", fn->name);
    dump_node(fn->body, out, 1);
  }

  for (Obj *g = prog->globals; g; g = g->next) {
    fprintf(out, "Global %s : %s\n", g->name, type_name(g->type));
  }
}
