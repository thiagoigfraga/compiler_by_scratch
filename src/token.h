#ifndef CBC_TOKEN_H
#define CBC_TOKEN_H

#include "common.h"

typedef enum {
  TOK_EOF,
  TOK_IDENT,
  TOK_NUM,
  TOK_PUNCT,
  TOK_KEYWORD,
} TokenKind;

struct Token {
  TokenKind kind;
  char *text;
  int len;
  long value;
  int line;
  int column;
  int offset;
};

typedef struct {
  Token *data;
  int len;
  int cap;
  const char *filename;
  const char *source;
} TokenVec;

const char *token_kind_name(TokenKind kind);
void lex_source(const char *filename, const char *source, TokenVec *out);
void free_tokens(TokenVec *tv);

bool token_text_eq(const Token *tok, const char *s);

#endif
