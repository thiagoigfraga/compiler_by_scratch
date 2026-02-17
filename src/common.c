#include "common.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "token.h"

static const char *g_filename;
static const char *g_source;

void set_error_context(const char *filename, const char *source) {
  g_filename = filename;
  g_source = source;
}

void *xmalloc(size_t size) {
  void *p = malloc(size);
  if (!p) {
    fatal("out of memory");
  }
  return p;
}

void *xcalloc(size_t count, size_t size) {
  void *p = calloc(count, size);
  if (!p) {
    fatal("out of memory");
  }
  return p;
}

char *xstrndup(const char *s, size_t n) {
  char *p = xmalloc(n + 1);
  memcpy(p, s, n);
  p[n] = '\0';
  return p;
}

char *xstrdup(const char *s) {
  return xstrndup(s, strlen(s));
}

int align_to(int value, int align) {
  return (value + align - 1) / align * align;
}

_Noreturn void fatal(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
  exit(1);
}

_Noreturn void error_at(Token *tok, const char *fmt, ...) {
  if (!tok) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
  }

  fprintf(stderr, "%s:%d:%d: error: ", g_filename ? g_filename : "<input>", tok->line,
          tok->column);
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);

  if (g_source) {
    const char *line_start = g_source + tok->offset;
    while (line_start > g_source && line_start[-1] != '\n') {
      line_start--;
    }
    const char *line_end = g_source + tok->offset;
    while (*line_end && *line_end != '\n') {
      line_end++;
    }

    fwrite(line_start, 1, (size_t)(line_end - line_start), stderr);
    fputc('\n', stderr);
    int caret = tok->column;
    if (caret < 1) {
      caret = 1;
    }
    for (int i = 1; i < caret; i++) {
      fputc(' ', stderr);
    }
    fputc('^', stderr);
    fputc('\n', stderr);
  }

  exit(1);
}

