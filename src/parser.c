#include "parser.h"

#include <stdlib.h>
#include <string.h>

typedef struct VarScope VarScope;
struct VarScope {
  char *name;
  Obj *obj;
  VarScope *next;
};

typedef struct Scope Scope;
struct Scope {
  VarScope *vars;
  Scope *next;
};

static TokenVec *g_tv;
static int g_pos;
static Program *g_prog;
static Scope *g_scope;
static Obj *g_cur_fn;

static Token *peek(void) { return &g_tv->data[g_pos]; }
static bool at_eof(void) { return peek()->kind == TOK_EOF; }

static bool consume(const char *s) {
  if (token_text_eq(peek(), s)) {
    g_pos++;
    return true;
  }
  return false;
}

static bool consume_keyword(const char *s) {
  Token *tok = peek();
  if (tok->kind == TOK_KEYWORD && token_text_eq(tok, s)) {
    g_pos++;
    return true;
  }
  return false;
}

static Token *expect(const char *s) {
  if (!token_text_eq(peek(), s)) {
    error_at(peek(), "expected '%s'", s);
  }
  return &g_tv->data[g_pos++];
}

static Token *expect_ident(void) {
  Token *tok = peek();
  if (tok->kind != TOK_IDENT) {
    error_at(tok, "expected identifier");
  }
  g_pos++;
  return tok;
}

static long expect_number(void) {
  Token *tok = peek();
  if (tok->kind != TOK_NUM) {
    error_at(tok, "expected number");
  }
  g_pos++;
  return tok->value;
}

static bool is_typename(void) { return peek()->kind == TOK_KEYWORD && token_text_eq(peek(), "int"); }

static void push_scope(void) {
  Scope *s = xcalloc(1, sizeof(*s));
  s->next = g_scope;
  g_scope = s;
}

static void pop_scope(void) {
  Scope *next = g_scope ? g_scope->next : NULL;
  g_scope = next;
}

static VarScope *find_varscope(const char *name) {
  for (Scope *s = g_scope; s; s = s->next) {
    for (VarScope *v = s->vars; v; v = v->next) {
      if (strcmp(v->name, name) == 0) {
        return v;
      }
    }
  }
  return NULL;
}

static VarScope *find_varscope_current(const char *name) {
  if (!g_scope) {
    return NULL;
  }
  for (VarScope *v = g_scope->vars; v; v = v->next) {
    if (strcmp(v->name, name) == 0) {
      return v;
    }
  }
  return NULL;
}

static Obj *find_global_var(const char *name) {
  for (Obj *g = g_prog->globals; g; g = g->next) {
    if (strcmp(g->name, name) == 0) {
      return g;
    }
  }
  return NULL;
}

static Obj *find_function(const char *name) {
  for (Obj *fn = g_prog->functions; fn; fn = fn->next) {
    if (strcmp(fn->name, name) == 0) {
      return fn;
    }
  }
  return NULL;
}

static void add_varscope(const char *name, Obj *obj) {
  if (!g_scope) {
    fatal("scope stack underflow");
  }
  VarScope *v = xcalloc(1, sizeof(*v));
  v->name = xstrdup(name);
  v->obj = obj;
  v->next = g_scope->vars;
  g_scope->vars = v;
}

static Obj *new_local(const char *name, Type *type) {
  if (find_varscope_current(name)) {
    error_at(peek(), "redefinition of local variable '%s'", name);
  }

  Obj *obj = obj_new_var(name, type, true);
  obj->next = g_cur_fn->locals;
  g_cur_fn->locals = obj;
  add_varscope(name, obj);
  return obj;
}

static Obj *new_global(const char *name, Type *type) {
  if (find_global_var(name)) {
    error_at(peek(), "redefinition of global variable '%s'", name);
  }
  Obj *obj = obj_new_var(name, type, false);
  obj_list_push(&g_prog->globals, obj);
  return obj;
}

static Type *parse_pointer(Type *base) {
  while (consume("*")) {
    base = type_ptr(base);
  }
  return base;
}

static Type *parse_array_suffix(Type *type) {
  int lens[16];
  int n = 0;
  while (consume("[")) {
    if (n >= (int)(sizeof(lens) / sizeof(lens[0]))) {
      error_at(peek(), "array rank too deep");
    }
    lens[n++] = (int)expect_number();
    expect("]");
  }
  for (int i = n - 1; i >= 0; i--) {
    type = type_array(type, lens[i]);
  }
  return type;
}

static Node *stmt(void);
static Node *expr(void);

static Node *compound_stmt_after_lbrace(Token *lbrace, bool make_scope) {
  if (make_scope) {
    push_scope();
  }

  Node *node = new_node(ND_BLOCK, lbrace);
  while (!consume("}")) {
    if (is_typename()) {
      Type *base = type_int();
      consume_keyword("int");

      Node *decls = new_node(ND_BLOCK, peek());
      for (;;) {
        Type *ty = parse_pointer(base);
        Token *name_tok = expect_ident();
        ty = parse_array_suffix(ty);

        Obj *var = new_local(name_tok->text, ty);
        Node *decl = new_node(ND_VAR_DECL, name_tok);
        decl->var = var;

        if (consume("=")) {
          decl->init_expr = expr();
        }

        nodelist_push(&decls->body, decl);
        if (!consume(",")) {
          break;
        }
      }
      expect(";");
      nodelist_push(&node->body, decls);
      continue;
    }

    nodelist_push(&node->body, stmt());
  }

  if (make_scope) {
    pop_scope();
  }

  return node;
}

static Node *stmt(void) {
  Token *tok = peek();

  if (consume_keyword("return")) {
    Node *node = new_node(ND_RETURN, tok);
    node->lhs = expr();
    expect(";");
    return node;
  }

  if (consume_keyword("if")) {
    Node *node = new_node(ND_IF, tok);
    expect("(");
    node->cond = expr();
    expect(")");
    node->then = stmt();
    if (consume_keyword("else")) {
      node->els = stmt();
    }
    return node;
  }

  if (consume_keyword("while")) {
    Node *node = new_node(ND_WHILE, tok);
    expect("(");
    node->cond = expr();
    expect(")");
    node->then = stmt();
    return node;
  }

  if (consume_keyword("for")) {
    Node *node = new_node(ND_FOR, tok);
    expect("(");

    if (!consume(";")) {
      if (is_typename()) {
        Type *base = type_int();
        consume_keyword("int");

        Node *decls = new_node(ND_BLOCK, peek());
        for (;;) {
          Type *ty = parse_pointer(base);
          Token *name_tok = expect_ident();
          ty = parse_array_suffix(ty);
          Obj *var = new_local(name_tok->text, ty);

          Node *decl = new_node(ND_VAR_DECL, name_tok);
          decl->var = var;
          if (consume("=")) {
            decl->init_expr = expr();
          }
          nodelist_push(&decls->body, decl);
          if (!consume(",")) {
            break;
          }
        }
        expect(";");
        node->init = decls;
      } else {
        Node *init_stmt = new_node(ND_EXPR_STMT, peek());
        init_stmt->lhs = expr();
        node->init = init_stmt;
        expect(";");
      }
    }

    if (!consume(";")) {
      node->cond = expr();
      expect(";");
    }

    if (!consume(")")) {
      node->inc = expr();
      expect(")");
    }

    node->then = stmt();
    return node;
  }

  if (consume("{")) {
    return compound_stmt_after_lbrace(tok, true);
  }

  Node *node = new_node(ND_EXPR_STMT, tok);
  node->lhs = expr();
  expect(";");
  return node;
}

static Node *assign(void);

static Node *primary(void) {
  Token *tok = peek();

  if (consume("(")) {
    Node *node = expr();
    expect(")");
    return node;
  }

  if (tok->kind == TOK_NUM) {
    g_pos++;
    return new_num(tok->value, tok);
  }

  if (tok->kind == TOK_IDENT) {
    g_pos++;
    if (consume("(")) {
      Node *call = new_node(ND_FUNCALL, tok);
      call->func_name = xstrdup(tok->text);
      if (!consume(")")) {
        do {
          nodelist_push(&call->args, assign());
        } while (consume(","));
        expect(")");
      }
      return call;
    }

    VarScope *v = find_varscope(tok->text);
    Obj *obj = v ? v->obj : find_global_var(tok->text);
    if (!obj) {
      error_at(tok, "undefined variable '%s'", tok->text);
    }

    Node *node = new_node(ND_VAR, tok);
    node->var = obj;
    return node;
  }

  error_at(tok, "expected expression");
}

static Node *postfix(void) {
  Node *node = primary();

  while (consume("[")) {
    Token *tok = peek();
    Node *idx = expr();
    expect("]");
    node = new_unary(ND_DEREF, new_binary(ND_ADD, node, idx, tok), tok);
  }

  return node;
}

static Node *unary(void) {
  Token *tok = peek();

  if (consume("+")) {
    return unary();
  }
  if (consume("-")) {
    return new_unary(ND_NEG, unary(), tok);
  }
  if (consume("&")) {
    return new_unary(ND_ADDR, unary(), tok);
  }
  if (consume("*")) {
    return new_unary(ND_DEREF, unary(), tok);
  }
  if (consume("!")) {
    return new_unary(ND_NOT, unary(), tok);
  }

  return postfix();
}

static Node *mul(void) {
  Node *node = unary();
  for (;;) {
    Token *tok = peek();
    if (consume("*")) {
      node = new_binary(ND_MUL, node, unary(), tok);
    } else if (consume("/")) {
      node = new_binary(ND_DIV, node, unary(), tok);
    } else if (consume("%")) {
      node = new_binary(ND_MOD, node, unary(), tok);
    } else {
      return node;
    }
  }
}

static Node *add(void) {
  Node *node = mul();
  for (;;) {
    Token *tok = peek();
    if (consume("+")) {
      node = new_binary(ND_ADD, node, mul(), tok);
    } else if (consume("-")) {
      node = new_binary(ND_SUB, node, mul(), tok);
    } else {
      return node;
    }
  }
}

static Node *relational(void) {
  Node *node = add();
  for (;;) {
    Token *tok = peek();
    if (consume("<")) {
      node = new_binary(ND_LT, node, add(), tok);
    } else if (consume("<=")) {
      node = new_binary(ND_LE, node, add(), tok);
    } else if (consume(">")) {
      node = new_binary(ND_LT, add(), node, tok);
    } else if (consume(">=")) {
      node = new_binary(ND_LE, add(), node, tok);
    } else {
      return node;
    }
  }
}

static Node *equality(void) {
  Node *node = relational();
  for (;;) {
    Token *tok = peek();
    if (consume("==")) {
      node = new_binary(ND_EQ, node, relational(), tok);
    } else if (consume("!=")) {
      node = new_binary(ND_NE, node, relational(), tok);
    } else {
      return node;
    }
  }
}

static Node *logical_and(void) {
  Node *node = equality();
  while (consume("&&")) {
    node = new_binary(ND_LOGAND, node, equality(), peek());
  }
  return node;
}

static Node *logical_or(void) {
  Node *node = logical_and();
  while (consume("||")) {
    node = new_binary(ND_LOGOR, node, logical_and(), peek());
  }
  return node;
}

static Node *assign(void) {
  Node *node = logical_or();
  if (consume("=")) {
    node = new_binary(ND_ASSIGN, node, assign(), peek());
  }
  return node;
}

static Node *expr(void) { return assign(); }

static Type *expect_base_type(void) {
  if (!consume_keyword("int")) {
    error_at(peek(), "expected type name");
  }
  return type_int();
}

static void parse_function(Type *ret_type, Token *name_tok) {
  char *fn_name = xstrdup(name_tok->text);

  Type **param_types = NULL;
  int param_count = 0;
  int param_cap = 0;
  Token **param_name_toks = NULL;

  if (!consume(")")) {
    do {
      Type *base = expect_base_type();
      Type *ty = parse_pointer(base);
      Token *param_name = expect_ident();
      ty = parse_array_suffix(ty);

      if (param_count == param_cap) {
        param_cap = param_cap ? param_cap * 2 : 8;
        param_types = realloc(param_types, sizeof(*param_types) * (size_t)param_cap);
        param_name_toks = realloc(param_name_toks, sizeof(*param_name_toks) * (size_t)param_cap);
        if (!param_types || !param_name_toks) {
          fatal("out of memory");
        }
      }
      param_types[param_count] = ty;
      param_name_toks[param_count] = param_name;
      param_count++;
    } while (consume(","));
    expect(")");
  }

  Obj *existing = find_function(fn_name);
  Type *fn_type = type_func(ret_type, param_types, param_count);

  Obj *fn = existing;
  if (!fn) {
    fn = obj_new_func(fn_name, fn_type);
    obj_list_push(&g_prog->functions, fn);
  } else if (fn->body) {
    error_at(name_tok, "redefinition of function '%s'", fn_name);
  }

  if (consume(";")) {
    fn->is_definition = false;
    return;
  }

  g_cur_fn = fn;
  g_cur_fn->params = xcalloc((size_t)param_count, sizeof(*g_cur_fn->params));
  g_cur_fn->param_count = param_count;

  push_scope();
  for (int i = 0; i < param_count; i++) {
    Obj *param = new_local(param_name_toks[i]->text, param_types[i]);
    g_cur_fn->params[i] = param;
  }

  expect("{");
  fn->body = compound_stmt_after_lbrace(name_tok, false);
  pop_scope();

  g_cur_fn = NULL;
}

static void parse_global_declaration(Type *base, Type *first_ptr, Token *first_name) {
  Type *ty = parse_array_suffix(first_ptr);
  Obj *var = new_global(first_name->text, ty);

  if (consume("=")) {
    Token *tok = peek();
    if (peek()->kind != TOK_NUM) {
      error_at(tok, "global initializer must be an integer constant");
    }
    Node *init = new_num(expect_number(), tok);
    var->init = init;
  }

  while (consume(",")) {
    Type *next_ty = parse_pointer(base);
    Token *name_tok = expect_ident();
    next_ty = parse_array_suffix(next_ty);

    Obj *next_var = new_global(name_tok->text, next_ty);
    if (consume("=")) {
      Token *tok = peek();
      if (peek()->kind != TOK_NUM) {
        error_at(tok, "global initializer must be an integer constant");
      }
      next_var->init = new_num(expect_number(), tok);
    }
  }

  expect(";");
}

Program *parse_tokens(TokenVec *tokens) {
  g_tv = tokens;
  g_pos = 0;
  g_prog = xcalloc(1, sizeof(*g_prog));
  g_scope = NULL;
  g_cur_fn = NULL;

  while (!at_eof()) {
    Type *base = expect_base_type();
    Type *first_ptr = parse_pointer(base);
    Token *name_tok = expect_ident();

    if (consume("(")) {
      parse_function(first_ptr, name_tok);
      continue;
    }

    parse_global_declaration(base, first_ptr, name_tok);
  }

  return g_prog;
}
