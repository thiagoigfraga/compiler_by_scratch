# cbc (Compiler by Scratch)

`cbc` is a small C compiler implemented in C that targets ARM64 assembly for macOS.

## Supported Mini-C features

- `int`, pointers, and fixed-size arrays
- Local and global variables
- Arithmetic: `+ - * / %`
- Comparisons: `== != < <= > >=`
- Logical: `&& || !`
- Unary: `- & *`
- Statements: expression statements, blocks, `if/else`, `while`, `for`, `return`
- Functions, recursion, and function calls (up to 8 arguments)
- Source-location diagnostics (`file:line:column`)

## Build

```bash
make
```

## CLI

```bash
./cbc input.c -S -o out.s
./cbc input.c --dump-tokens
./cbc input.c --dump-ast
./cbc input.c --check
```

## Run generated code

```bash
./cbc examples.c -S -o out.s
clang out.s -o out
./out
echo $?
```

## Tests

```bash
make test
```

The test suite includes:

- End-to-end compile/link/run checks
- Negative semantic/diagnostic checks
- Lexer and parser snapshot tests
