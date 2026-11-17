#!/usr/bin/env bash
set -u

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
compiler=${CC:-gcc}
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT

if [[ -t 1 && -z ${NO_COLOR:-} ]]; then
    GREEN=$'\033[32m'
    RED=$'\033[31m'
    RESET=$'\033[0m'
else
    GREEN=''
    RED=''
    RESET=''
fi

passed=0
failed=0

cat > "$tmp_dir/semantic_main.c" <<'C_EOF'
#include "parser.h"
#include "semantics.h"

int main(void) {
    Scanner scanner;
    scanner_init(&scanner, stdin);
    String attribute;
    if (strInit(&attribute) != 0) return 70;

    Parser parser;
    int result = parser_init(&parser, &scanner, &attribute);
    if (result == 0) result = parse_program(&parser);
    if (result == 0) result = semantic_analyze(parser.ast);

    node_free(parser.ast);
    strFree(&parser.token_attribute);
    return result;
}
C_EOF

if ! "$compiler" -std=c11 -Wall -Wextra -Werror -Wno-error=maybe-uninitialized \
    -I "$repo_dir" "$tmp_dir/semantic_main.c" \
    "$repo_dir/scanner.c" "$repo_dir/parser.c" "$repo_dir/expressions.c" \
    "$repo_dir/semantics.c" "$repo_dir/symtable.c" "$repo_dir/scope.c" \
    "$repo_dir/errors.c" "$repo_dir/str_manage.c" "$repo_dir/ast.c" \
    -o "$tmp_dir/semantic-test"; then
    printf 'Zostavenie semantic test drivera zlyhalo.\n' >&2
    exit 70
fi

if ! "$compiler" -std=c11 -Wall -Wextra -Werror -I "$repo_dir" \
    "$repo_dir/tests/unit/modules_test.c" "$repo_dir/semantics.c" \
    "$repo_dir/symtable.c" "$repo_dir/scope.c" "$repo_dir/ast.c" \
    "$repo_dir/str_manage.c" \
    -o "$tmp_dir/module-unit-test"; then
    printf 'Zostavenie module unit testov zlyhalo.\n' >&2
    exit 70
fi
if "$tmp_dir/module-unit-test" >"$tmp_dir/unit.out" 2>&1; then
    printf '%sPASS%s [unit] modules_test.c\n' "$GREEN" "$RESET"
    ((passed += 1))
else
    result=$?
    printf '%sFAIL%s [unit, exit %s] modules_test.c\n' "$RED" "$RESET" "$result"
    if [[ -s "$tmp_dir/unit.out" ]]; then cat "$tmp_dir/unit.out"; fi
    ((failed += 1))
fi
run_one() {
    local file=$1 expected result output
    if [[ "$file" == */valid/* ]]; then expected=0
    else expected=${file%/*}; expected=${expected##*/}; fi

    output=$("$tmp_dir/semantic-test" < "$file" 2>&1)
    result=$?
    if [[ $result -eq $expected ]]; then
        printf '%sPASS%s [%s] %s\n' "$GREEN" "$RESET" "$expected" "${file#"$repo_dir/"}"
        ((passed += 1))
    else
        printf '%sFAIL%s [expected %s, got %s] %s\n' "$RED" "$RESET" "$expected" "$result" "${file#"$repo_dir/"}"
        if [[ -n "$output" ]]; then printf '%s\n' "$output" | sed 's/^/  /'; fi
        ((failed += 1))
    fi
}

while IFS= read -r -d '' file; do run_one "$file"; done \
    < <(find "$repo_dir/tests/semantic" -type f -name '*.scala' -print0 | sort -z)

if (( failed == 0 )); then color=$GREEN; else color=$RED; fi
printf '\n%sSemantic tests: %d passed, %d failed%s\n' "$color" "$passed" "$failed" "$RESET"
(( failed == 0 ))
