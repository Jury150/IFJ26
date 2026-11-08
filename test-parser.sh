#!/usr/bin/env bash
set -u

if [[ $# -ne 1 ]]; then
    echo "Pouzitie: bash test-parser.sh cesta/k/suboru.scala" >&2
    exit 64
fi

source_file=$1
if [[ ! -r "$source_file" ]]; then
    echo "Subor sa neda precitat: $source_file" >&2
    exit 66
fi

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT

cat > "$tmp_dir/parse_main.c" <<'EOF'
#include "parser.h"

int main(void) {
    Scanner scanner;
    scanner_init(&scanner, stdin);

    String attribute;
    if (strInit(&attribute) != 0) return 70;

    Parser parser;
    int result = parser_init(&parser, &scanner, &attribute);
    if (result == 0) result = parse_program(&parser);

    strFree(&attribute);
    return result;
}
EOF

compiler=${CC:-gcc}
if ! "$compiler" -std=c11 -Wall -Werror -Wextra -Wno-error=maybe-uninitialized \
    -I "$repo_dir" "$tmp_dir/parse_main.c" \
    "$repo_dir/scanner.c" "$repo_dir/parser.c" "$repo_dir/errors.c" \
    "$repo_dir/str_manage.c" "$repo_dir/expressions.c" \
    -o "$tmp_dir/ifj-parse"; then
    echo "Zostavenie parsera zlyhalo." >&2
    exit 70
fi

if "$tmp_dir/ifj-parse" < "$source_file" >"$tmp_dir/parser-output.log" 2>&1; then
    cat "$tmp_dir/parser-output.log"
    echo "Syntakticka analyza: OK ($source_file)"
else
    result=$?
    cat "$tmp_dir/parser-output.log"
    if [[ $result -eq 2 ]]; then
        if ! grep -q "Syntakticka chyba" "$tmp_dir/parser-output.log"; then
            echo "Parser vratil syntakticku chybu, ale syntax_error() sa pri nej nezavolala." >&2
        fi
        echo "Syntakticka analyza: CHYBA ($source_file)" >&2
    else
        echo "Parser skoncil s kodom $result ($source_file)" >&2
    fi
    exit "$result"
fi
