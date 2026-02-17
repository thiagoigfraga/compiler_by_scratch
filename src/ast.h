#ifndef CBC_AST_H
#define CBC_AST_H

#include "token.h"
#include "type.h"

typedef struct Node Node;
typedef struct NodeList NodeList;
typedef struct Obj Obj;

typedef enum {
  OBJ_VAR,
  OBJ_FUNC,
} ObjKind;

typedef enum {
  ND_NUM,
  ND_VAR,
  ND_ASSIGN,
  ND_ADD,
  ND_SUB,
  ND_MUL,
  ND_DIV,
  ND_MOD,
  ND_EQ,
  ND_NE,
  ND_LT,
  ND_LE,
  ND_LOGAND,
  ND_LOGOR,
  ND_NEG,
  ND_NOT,
  ND_ADDR,
  ND_DEREF,
  ND_RETURN,
  ND_EXPR_STMT,
  ND_BLOCK,
  ND_IF,
  ND_WHILE,
  ND_FOR,
  ND_FUNCALL,
  ND_VAR_DECL,
} NodeKind;

struct NodeList {
  Node **items;
  int len;
  int cap;
};

struct Node {
  NodeKind kind;
  Token *tok;
  Type *type;

  Node *lhs;
  Node *rhs;

  long val;

  Obj *var;
  char *func_name;
  NodeList args;

  Node *cond;
  Node *then;
  Node *els;

  Node *init;
  Node *inc;

  NodeList body;

  Node *init_expr;
};

struct Obj {
  ObjKind kind;
  char *name;
  Type *type;

  bool is_local;
  bool is_definition;

  int offset;

  Node *init;

  Obj **params;
  int param_count;
  Node *body;
  Obj *locals;
  int stack_size;

  Obj *next;
};

typedef struct {
  Obj *globals;
  Obj *functions;
} Program;

Node *new_node(NodeKind kind, Token *tok);
Node *new_binary(NodeKind kind, Node *lhs, Node *rhs, Token *tok);
Node *new_unary(NodeKind kind, Node *expr, Token *tok);
Node *new_num(long val, Token *tok);
void nodelist_push(NodeList *list, Node *node);

Obj *obj_new_var(const char *name, Type *type, bool is_local);
Obj *obj_new_func(const char *name, Type *type);
void obj_list_push(Obj **head, Obj *obj);

void dump_ast_program(const Program *prog, FILE *out);

#endif
