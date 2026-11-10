#!/usr/bin/env bash
set -u

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
tests_dir="$repo_dir/tests"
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

cat > "$tmp_dir/parse_main.c" <<'C_EOF'
#include "parser.h"

int main(void) {
    Scanner scanner;
    scanner_init(&scanner, stdin);

    String attribute;
    if (strInit(&attribute) != 0) return 70;

    Parser parser;
    int result = parser_init(&parser, &scanner, &attribute);
    if (result == 0) result = parse_program(&parser);

    node_free(parser.ast);
    // parser si drzi zivu kopiu bufferu (scanner ho realokuje), uvolnuje sa ta
    strFree(&parser.token_attribute);
    return result;
}
C_EOF

if ! "$compiler" -std=c11 -Wall -Wextra -Werror -Wno-error=maybe-uninitialized \
    -I "$repo_dir" "$tmp_dir/parse_main.c" \
    "$repo_dir/scanner.c" "$repo_dir/parser.c" "$repo_dir/errors.c" \
    "$repo_dir/str_manage.c" "$repo_dir/expressions.c" "$repo_dir/ast.c" \
    -o "$tmp_dir/ifj-parse"; then
    printf '%sZostavenie parsera zlyhalo.%s\n' "$RED" "$RESET" >&2
    exit 70
fi

expected_code() {
    case "$1" in
        */invalid/lexical/*) printf '1' ;;
        */invalid/syntax/*) printf '2' ;;
        *) printf '0' ;;
    esac
}

run_one() {
    local file=$1 expected result output
    if [[ ! -r "$file" ]]; then
        printf '%sFAIL%s subor sa neda precitat: %s\n' "$RED" "$RESET" "$file" >&2
        return 1
    fi

    expected=$(expected_code "$file")
    output=$("$tmp_dir/ifj-parse" < "$file" 2>&1)
    result=$?
    if [[ $result -eq $expected ]]; then
        printf '%sPASS%s [%s] %s\n' "$GREEN" "$RESET" "$expected" "$file"
        return 0
    fi

    printf '%sFAIL%s [ocakavane %s, dostane %s] %s\n' "$RED" "$RESET" "$expected" "$result" "$file"
    if [[ -n "$output" ]]; then printf '%s\n' "$output" | sed 's/^/  /'; fi
    return 1
}

if [[ $# -gt 0 ]]; then
    failed=0
    for file in "$@"; do
        run_one "$file" || ((failed += 1))
    done
    if (( failed == 0 )); then color=$GREEN; else color=$RED; fi
    printf '\n%sVysledok: %d preslo, %d zlyhalo%s\n' "$color" "$(( $# - failed ))" "$failed" "$RESET"
    (( failed == 0 ))
    exit $?
fi

passed=0
failed=0
while IFS= read -r -d '' file; do
    if run_one "$file"; then ((passed += 1)); else ((failed += 1)); fi
done < <(find "$tests_dir" -type f -name '*.scala' -print0 | sort -z)

if (( failed == 0 )); then color=$GREEN; else color=$RED; fi
printf '\n%sVysledok: %d preslo, %d zlyhalo%s\n' "$color" "$passed" "$failed" "$RESET"
(( failed == 0 ))
