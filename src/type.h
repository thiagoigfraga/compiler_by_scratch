#ifndef CBC_TYPE_H
#define CBC_TYPE_H

#include "common.h"

typedef enum {
  TY_INT,
  TY_PTR,
  TY_ARRAY,
  TY_FUNC,
} TypeKind;

typedef struct Type Type;
struct Type {
  TypeKind kind;
  Type *base;
  int array_len;
  Type **params;
  int param_count;
  int size;
  int align;
};

Type *type_int(void);
Type *type_ptr(Type *base);
Type *type_array(Type *base, int len);
Type *type_func(Type *ret, Type **params, int param_count);
bool type_equal(const Type *a, const Type *b);
bool type_is_integer(const Type *t);
bool type_is_pointer(const Type *t);
const char *type_name(const Type *t);

#endif
