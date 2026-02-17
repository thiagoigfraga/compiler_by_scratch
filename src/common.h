#ifndef CBC_COMMON_H
#define CBC_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct Token Token;

_Noreturn void fatal(const char *fmt, ...);
_Noreturn void error_at(Token *tok, const char *fmt, ...);
void set_error_context(const char *filename, const char *source);

void *xmalloc(size_t size);
void *xcalloc(size_t count, size_t size);
char *xstrndup(const char *s, size_t n);
char *xstrdup(const char *s);
int align_to(int value, int align);

#endif
