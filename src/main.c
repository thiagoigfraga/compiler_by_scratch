#include "ast.h"
#include "codegen_arm64.h"
#include "parser.h"
#include "sema.h"
#include "token.h"

#include <stdlib.h>
#include <string.h>

static void usage(void) {
  fprintf(stderr,
          "usage: cbc <input.c> [options]\n"
          "options:\n"
          "  -S               emit assembly\n"
          "  -o <file>        output path (default: out.s)\n"
          "  --dump-tokens    dump token stream\n"
          "  --dump-ast       dump parsed AST\n"
          "  --check          parse + semantic check only\n");
  exit(1);
}

static char *read_file(const char *path) {
  FILE *fp = fopen(path, "rb");
  if (!fp) {
    fatal("failed to open '%s'", path);
  }

  if (fseek(fp, 0, SEEK_END) != 0) {
    fatal("failed to seek '%s'", path);
  }
  long size = ftell(fp);
  if (size < 0) {
    fatal("failed to tell size for '%s'", path);
  }
  rewind(fp);

  char *buf = xmalloc((size_t)size + 1);
  size_t nread = fread(buf, 1, (size_t)size, fp);
  fclose(fp);

  if (nread != (size_t)size) {
    fatal("failed to read '%s'", path);
  }
  buf[size] = '\0';
  return buf;
}

int main(int argc, char **argv) {
  const char *input = NULL;
  const char *output = "out.s";
  bool dump_tokens = false;
  bool dump_ast = false;
  bool check_only = false;

  if (argc < 2) {
    usage();
  }

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-S") == 0) {
      continue;
    }
    if (strcmp(argv[i], "-o") == 0) {
      if (i + 1 >= argc) {
        usage();
      }
      output = argv[++i];
      continue;
    }
    if (strcmp(argv[i], "--dump-tokens") == 0) {
      dump_tokens = true;
      continue;
    }
    if (strcmp(argv[i], "--dump-ast") == 0) {
      dump_ast = true;
      continue;
    }
    if (strcmp(argv[i], "--check") == 0) {
      check_only = true;
      continue;
    }
    if (argv[i][0] == '-') {
      usage();
    }
    if (input) {
      fatal("multiple input files are not supported yet");
    }
    input = argv[i];
  }

  if (!input) {
    usage();
  }

  char *source = read_file(input);
  set_error_context(input, source);

  TokenVec tv = {0};
  lex_source(input, source, &tv);

  if (dump_tokens) {
    for (int i = 0; i < tv.len; i++) {
      Token *tok = &tv.data[i];
      if (tok->kind == TOK_NUM) {
        printf("%d:%d %-8s %-12s value=%ld\n", tok->line, tok->column,
               token_kind_name(tok->kind), tok->text, tok->value);
      } else {
        printf("%d:%d %-8s %s\n", tok->line, tok->column, token_kind_name(tok->kind),
               tok->text);
      }
    }
    if (!dump_ast && !check_only) {
      free_tokens(&tv);
      free(source);
      return 0;
    }
  }

  Program *prog = parse_tokens(&tv);

  if (dump_ast) {
    dump_ast_program(prog, stdout);
    if (!check_only) {
      free_tokens(&tv);
      free(source);
      return 0;
    }
  }

  sema_analyze_program(prog);
  if (check_only) {
    free_tokens(&tv);
    free(source);
    return 0;
  }

  FILE *out = fopen(output, "wb");
  if (!out) {
    fatal("failed to open output '%s'", output);
  }
  codegen_arm64(prog, out);
  fclose(out);

  free_tokens(&tv);
  free(source);
  return 0;
}
