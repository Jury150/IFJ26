#!/usr/bin/env bash
set -u

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
if [[ $# -ne 1 ]]; then
    printf 'Pouzitie: %s subor.scala\n' "${0##*/}" >&2
    exit 64
fi
source_file=$1
if [[ ! -r "$source_file" || ! -f "$source_file" ]]; then
    printf 'Subor sa neda precitat: %s\n' "$source_file" >&2
    exit 66
fi

compiler=${CC:-gcc}
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT

cat > "$tmp_dir/dump_ast_main.c" <<'C_EOF'
#include "parser.h"

int main(void) {
    Scanner scanner;
    scanner_init(&scanner, stdin);

    String attribute;
    if (strInit(&attribute) != 0) return 70;

    Parser parser;
    int result = parser_init(&parser, &scanner, &attribute);
    if (result == 0) result = parse_program(&parser);
    if (result == 0) node_dump(parser.ast, 0);

    node_free(parser.ast);
    strFree(&parser.token_attribute);
    return result;
}
C_EOF

if ! "$compiler" -std=c11 -Wall -Wextra -Werror -Wno-error=maybe-uninitialized \
    -I "$repo_dir" "$tmp_dir/dump_ast_main.c" \
    "$repo_dir/scanner.c" "$repo_dir/parser.c" "$repo_dir/errors.c" \
    "$repo_dir/str_manage.c" "$repo_dir/expressions.c" "$repo_dir/ast.c" \
    -o "$tmp_dir/dump-ast"; then
    printf 'Zostavenie AST dumpera zlyhalo.\n' >&2
    exit 70
fi

"$tmp_dir/dump-ast" < "$source_file"
