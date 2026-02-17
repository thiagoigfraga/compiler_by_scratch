#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CBC="$ROOT/cbc"
TMP="$ROOT/.tmp-tests"

rm -rf "$TMP"
mkdir -p "$TMP"

pass() {
  printf "[PASS] %s\n" "$1"
}

fail() {
  printf "[FAIL] %s\n" "$1"
  exit 1
}

run_case() {
  local src="$1"
  local expected="$2"
  local name
  name="$(basename "$src")"

  "$CBC" "$src" -S -o "$TMP/$name.s"
  clang "$TMP/$name.s" -o "$TMP/$name.out"

  set +e
  "$TMP/$name.out"
  local status=$?
  set -e

  if [[ "$status" != "$expected" ]]; then
    fail "e2e $name expected exit $expected got $status"
  fi

  pass "e2e $name"
}

run_negative() {
  local src="$1"
  local name
  name="$(basename "$src")"

  set +e
  "$CBC" "$src" --check >"$TMP/$name.stdout" 2>"$TMP/$name.stderr"
  local status=$?
  set -e

  if [[ "$status" -eq 0 ]]; then
    fail "negative $name should fail"
  fi

  if ! grep -q "error:" "$TMP/$name.stderr"; then
    fail "negative $name missing diagnostics"
  fi

  pass "negative $name"
}

snapshot_test() {
  local title="$1"
  local cmd="$2"
  local expected="$3"
  local out="$TMP/$title.out"

  eval "$cmd" >"$out"
  if ! diff -u "$expected" "$out" >/dev/null; then
    diff -u "$expected" "$out" || true
    fail "snapshot $title"
  fi
  pass "snapshot $title"
}

run_case "$ROOT/tests/cases/arithmetic.c" 9
run_case "$ROOT/tests/cases/control_flow.c" 55
run_case "$ROOT/tests/cases/recursion.c" 141
run_case "$ROOT/tests/cases/pointers_arrays.c" 50
run_case "$ROOT/tests/cases/functions_globals.c" 42

run_negative "$ROOT/tests/negative/undefined_var.c"
run_negative "$ROOT/tests/negative/bad_assign.c"

snapshot_test lexer "\"$CBC\" \"$ROOT/tests/unit/lexer_input.c\" --dump-tokens" "$ROOT/tests/expected/lexer.tokens"
snapshot_test parser "\"$CBC\" \"$ROOT/tests/unit/parser_input.c\" --dump-ast" "$ROOT/tests/expected/parser.ast"

"$CBC" "$ROOT/tests/unit/parser_input.c" --check
pass "sema check"

printf "\nAll tests passed.\n"
