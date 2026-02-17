#include "token.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static void token_push(TokenVec *tv, Token tok) {
  if (tv->len == tv->cap) {
    tv->cap = tv->cap ? tv->cap * 2 : 128;
    tv->data = realloc(tv->data, sizeof(*tv->data) * (size_t)tv->cap);
    if (!tv->data) {
      fatal("out of memory");
    }
  }
  tv->data[tv->len++] = tok;
}

static bool is_keyword_text(const char *s) {
  static const char *kw[] = {"return", "if", "else", "while", "for", "int", "sizeof"};
  for (size_t i = 0; i < sizeof(kw) / sizeof(kw[0]); i++) {
    if (strcmp(s, kw[i]) == 0) {
      return true;
    }
  }
  return false;
}

const char *token_kind_name(TokenKind kind) {
  switch (kind) {
  case TOK_EOF:
    return "EOF";
  case TOK_IDENT:
    return "IDENT";
  case TOK_NUM:
    return "NUM";
  case TOK_PUNCT:
    return "PUNCT";
  case TOK_KEYWORD:
    return "KEYWORD";
  }
  return "?";
}

bool token_text_eq(const Token *tok, const char *s) {
  return tok && tok->len == (int)strlen(s) && strncmp(tok->text, s, (size_t)tok->len) == 0;
}

void lex_source(const char *filename, const char *source, TokenVec *out) {
  memset(out, 0, sizeof(*out));
  out->filename = filename;
  out->source = source;

  int line = 1;
  int col = 1;
  int off = 0;
  const char *p = source;

  while (*p) {
    if (isspace((unsigned char)*p)) {
      if (*p == '\n') {
        line++;
        col = 1;
      } else {
        col++;
      }
      p++;
      off++;
      continue;
    }

    if (p[0] == '/' && p[1] == '/') {
      p += 2;
      off += 2;
      col += 2;
      while (*p && *p != '\n') {
        p++;
        off++;
        col++;
      }
      continue;
    }

    if (p[0] == '/' && p[1] == '*') {
      int start_line = line;
      int start_col = col;
      p += 2;
      off += 2;
      col += 2;
      while (*p && !(p[0] == '*' && p[1] == '/')) {
        if (*p == '\n') {
          line++;
          col = 1;
        } else {
          col++;
        }
        p++;
        off++;
      }
      if (!*p) {
        Token fake = {
            .line = start_line,
            .column = start_col,
            .offset = off,
        };
        error_at(&fake, "unterminated block comment");
      }
      p += 2;
      off += 2;
      col += 2;
      continue;
    }

    if (isalpha((unsigned char)*p) || *p == '_') {
      const char *start = p;
      int start_col = col;
      int start_off = off;
      while (isalnum((unsigned char)*p) || *p == '_') {
        p++;
        off++;
        col++;
      }
      int len = (int)(p - start);
      char *text = xstrndup(start, (size_t)len);
      Token tok = {
          .kind = is_keyword_text(text) ? TOK_KEYWORD : TOK_IDENT,
          .text = text,
          .len = len,
          .line = line,
          .column = start_col,
          .offset = start_off,
      };
      token_push(out, tok);
      continue;
    }

    if (isdigit((unsigned char)*p)) {
      const char *start = p;
      int start_col = col;
      int start_off = off;
      long v = 0;
      while (isdigit((unsigned char)*p)) {
        v = v * 10 + (*p - '0');
        p++;
        off++;
        col++;
      }
      int len = (int)(p - start);
      Token tok = {
          .kind = TOK_NUM,
          .text = xstrndup(start, (size_t)len),
          .len = len,
          .value = v,
          .line = line,
          .column = start_col,
          .offset = start_off,
      };
      token_push(out, tok);
      continue;
    }

    static const char *two_char_ops[] = {"==", "!=", "<=", ">=", "&&", "||"};
    bool matched = false;
    for (size_t i = 0; i < sizeof(two_char_ops) / sizeof(two_char_ops[0]); i++) {
      if (strncmp(p, two_char_ops[i], 2) == 0) {
        Token tok = {
            .kind = TOK_PUNCT,
            .text = xstrndup(p, 2),
            .len = 2,
            .line = line,
            .column = col,
            .offset = off,
        };
        token_push(out, tok);
        p += 2;
        off += 2;
        col += 2;
        matched = true;
        break;
      }
    }
    if (matched) {
      continue;
    }

    const char *single = "+-*/%(){}[];,<>=&!";
    if (strchr(single, *p)) {
      Token tok = {
          .kind = TOK_PUNCT,
          .text = xstrndup(p, 1),
          .len = 1,
          .line = line,
          .column = col,
          .offset = off,
      };
      token_push(out, tok);
      p++;
      off++;
      col++;
      continue;
    }

    Token fake = {
        .line = line,
        .column = col,
        .offset = off,
    };
    error_at(&fake, "unexpected character: '%c'", *p);
  }

  Token eof = {
      .kind = TOK_EOF,
      .text = xstrdup("<eof>"),
      .len = 5,
      .line = line,
      .column = col,
      .offset = off,
  };
  token_push(out, eof);
}

void free_tokens(TokenVec *tv) {
  for (int i = 0; i < tv->len; i++) {
    free(tv->data[i].text);
  }
  free(tv->data);
  memset(tv, 0, sizeof(*tv));
}
