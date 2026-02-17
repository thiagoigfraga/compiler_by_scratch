#include "type.h"

#include <stdio.h>

Type *type_int(void) {
  static Type t = {
      .kind = TY_INT,
      .size = 4,
      .align = 4,
  };
  return &t;
}

Type *type_ptr(Type *base) {
  Type *t = xcalloc(1, sizeof(*t));
  t->kind = TY_PTR;
  t->base = base;
  t->size = 8;
  t->align = 8;
  return t;
}

Type *type_array(Type *base, int len) {
  Type *t = xcalloc(1, sizeof(*t));
  t->kind = TY_ARRAY;
  t->base = base;
  t->array_len = len;
  t->size = base->size * len;
  t->align = base->align;
  return t;
}

Type *type_func(Type *ret, Type **params, int param_count) {
  Type *t = xcalloc(1, sizeof(*t));
  t->kind = TY_FUNC;
  t->base = ret;
  t->params = params;
  t->param_count = param_count;
  t->size = 1;
  t->align = 1;
  return t;
}

bool type_equal(const Type *a, const Type *b) {
  if (a == b) {
    return true;
  }
  if (!a || !b || a->kind != b->kind) {
    return false;
  }

  switch (a->kind) {
  case TY_INT:
    return true;
  case TY_PTR:
    return type_equal(a->base, b->base);
  case TY_ARRAY:
    return a->array_len == b->array_len && type_equal(a->base, b->base);
  case TY_FUNC:
    if (!type_equal(a->base, b->base) || a->param_count != b->param_count) {
      return false;
    }
    for (int i = 0; i < a->param_count; i++) {
      if (!type_equal(a->params[i], b->params[i])) {
        return false;
      }
    }
    return true;
  }

  return false;
}

bool type_is_integer(const Type *t) {
  return t && t->kind == TY_INT;
}

bool type_is_pointer(const Type *t) {
  return t && (t->kind == TY_PTR || t->kind == TY_ARRAY);
}

const char *type_name(const Type *t) {
  if (!t) {
    return "<null>";
  }
  static char buf[128];
  switch (t->kind) {
  case TY_INT:
    return "int";
  case TY_PTR:
    snprintf(buf, sizeof(buf), "%s*", type_name(t->base));
    return buf;
  case TY_ARRAY:
    snprintf(buf, sizeof(buf), "%s[%d]", type_name(t->base), t->array_len);
    return buf;
  case TY_FUNC:
    return "function";
  }
  return "<unknown>";
}

