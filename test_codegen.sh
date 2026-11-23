#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

make
mkdir -p build
work_dir=$(mktemp -d build/codegen.XXXXXX)

check() {
    local source=$1
    local input=$2
    local expected=$3
    local expected_status=${4:-0}
    local actual_status=0
    
    ./ifj26 < "$source" > "$work_dir/program.ifjcode"

    
    printf '%s' "$input" |
        docker run --rm -i \
            -v "$PWD":/work:ro \
            ifj26-interpreter "$work_dir/program.ifjcode" \
            > "$work_dir/actual" \
            2> "$work_dir/stderr" ||
        actual_status=$?

    if [[ "$actual_status" -ne "$expected_status" ]]; then
        printf 'FAIL %s: ocakavany kod %s, skutocny %s\n' \
            "$source" "$expected_status" "$actual_status" >&2
        cat "$work_dir/stderr" >&2
        return 1
    fi

    printf '%s' "$expected" > "$work_dir/expected"

    diff -u "$work_dir/expected" "$work_dir/actual"

    printf 'PASS %s\n' "$source"
}

check tests/valid/codegen_temporaries.scala '' \
    $'65\nletter=B!\n'

check tests/valid/codegen_while.scala '' \
    $'AAA\n'

check tests/valid/codegen_if_while.scala '' \
    $'AABB\n'

check tests/valid/codegen_main_return.scala '' \
    $'0\n1\n'

check tests/valid/codegen_conversions.scala '' \
    $'3\n0\n12\n-12\n7\n'

check tests/valid/codegen_functions.scala '' \
    $'5\n120\n3\nhotovo\n'

check tests/valid/codegen_ascii.scala '' \
    $'-1\n-1\n-1\n127\n1\n'

check tests/valid/codegen_substr.scala '' \
    $'BCD||ABCDE\n'

check tests/valid/codegen_to_str.scala '' \
    $'-42\nvalue=12.50\nabc\n()\n'

check tests/valid/codegen_print_unit.scala '' \
    $'start\n()\nfinish\nend\n'

check tests/strings.scala $'abc\n' \
    $'cba\nabc\nlength: 3\nhalf: 1.50\n'

check tests/factorial.scala $'5\n' \
    $'iterative: 120\nrecursive: 120\n'

check_substr_error() {
    local text=$1
    local start=$2
    local end=$3
    local source="$work_dir/invalid_substr.scala"

    printf 'import ifj26.*\n
@main def main(): Unit =
  val start = %s
  val end = %s
  val part = subStr("%s", start, end)
' "$start" "$end" "$text" > "$source"

    check "$source" '' '' 40
}

check_substr_error "ABC" -1 2
check_substr_error "ABC" 0 -1
check_substr_error "ABC" 2 1
check_substr_error "ABC" 3 3
check_substr_error "ABC" 0 4
check_substr_error "" 0 0

for code in -1 128; do
    source="$work_dir/invalid_chr.scala"

    printf 'import ifj26.*\n
@main def main(): Unit =
  val code = %s
  val character = chr(code)
' "$code" > "$source"

    check "$source" '' '' 58
done

printf '\nVsetkych 20 testov generatora preslo.\n'