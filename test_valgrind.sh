#!/usr/bin/env bash
set -u
set -o pipefail

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

for tool in valgrind make timeout; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Chyba: chyba prikaz %s.\n' "$tool" >&2
        exit 2
    fi
done

files=()
if (( $# > 0 )); then
    for file in "$@"; do
        if [[ ! -f "$file" || ! -r "$file" ]]; then
            printf 'Subor sa neda precitat: %s\n' "$file" >&2
            exit 2
        fi
        files+=("$file")
    done
else
    mapfile -d '' -t files < <(
        find "$repo_dir/tests" -type f -name '*.scala' -print0 | sort -z
    )
fi

if (( ${#files[@]} == 0 )); then
    printf 'Nenasli sa ziadne testovacie vstupy.\n' >&2
    exit 2
fi

mkdir -p "$repo_dir/build" || exit 2
run_dir=$(mktemp -d "$repo_dir/build/valgrind.XXXXXX") || exit 2
printf 'Logy: %s\n' "$run_dir"

if ! make -C "$repo_dir" -B TARGET="$run_dir/ifj" \
    CFLAGS='-std=c11 -Wall -Wextra -Werror -g -O0' \
    >"$run_dir/build.log" 2>&1; then
    cat "$run_dir/build.log" >&2
    printf 'Zostavenie zlyhalo.\n' >&2
    exit 2
fi

printf 'input\texit\tresult\tvalgrind_log\n' >"$run_dir/results.tsv"
passed=0
memory_failed=0
execution_failed=0
index=0

for file in "${files[@]}"; do
    ((index += 1))
    name=${file#"$repo_dir/"}
    prefix="$run_dir/$(printf '%03d' "$index")-$(basename -- "$file")"

    # 98 je vyhradene pre chybu zachytenu Valgrindom.
    # Bezny chybovy kod analyzy 1..7 alebo 10 nie je pamatova chyba.
    if LC_ALL=C TMPDIR="$run_dir" timeout --kill-after=5s 30s \
        valgrind --tool=memcheck --vgdb=no \
        --leak-check=full --show-leak-kinds=all \
        --errors-for-leak-kinds=definite,indirect,possible \
        --track-origins=yes --error-exitcode=98 \
        --log-file="$prefix.valgrind.log" \
        "$run_dir/ifj" <"$file" \
        >"$prefix.stdout" 2>"$prefix.stderr"; then
        result=0
    else
        result=$?
    fi

    case "$result" in
        98)
            label=MEMORY_FAIL
            ((memory_failed += 1))
            ;;
        0|1|2|3|4|5|6|7|10)
            if grep -Eq 'ERROR SUMMARY: 0 errors' "$prefix.valgrind.log"; then
                label=PASS
                ((passed += 1))
            else
                label=RUN_FAIL
                ((execution_failed += 1))
            fi
            ;;
        *)
            # Patria sem pady, timeout (124) aj interna chyba analyzy (99).
            label=RUN_FAIL
            ((execution_failed += 1))
            ;;
    esac

    printf '%s [exit %s] %s\n' "$label" "$result" "$name"
    printf '%s\t%s\t%s\t%s\n' "$name" "$result" "$label" \
        "$prefix.valgrind.log" >>"$run_dir/results.tsv"

    if [[ "$label" != PASS ]]; then
        printf '  Valgrind: %s\n  stderr:   %s\n' \
            "$prefix.valgrind.log" "$prefix.stderr"
    fi
done

printf '\nVysledok: %d bez pamatovych chyb, %d pamatovych chyb, %d chyb behu.\n' \
    "$passed" "$memory_failed" "$execution_failed"
printf 'Suhrn a podrobne logy: %s\n' "$run_dir"
printf 'Kontroluje sa pamat; spravnost chybovych kodov overuje make test.\n'

(( memory_failed == 0 && execution_failed == 0 ))
