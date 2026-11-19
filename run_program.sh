#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    printf 'Pouzitie: %s zdrojovy_subor.scala\n' "${0##*/}" >&2
    exit 64
fi

source_file=$1
if [[ ! -f "$source_file" || ! -r "$source_file" ]]; then
    printf 'Zdrojovy subor sa neda precitat: %s\n' "$source_file" >&2
    exit 66
fi

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
compiler=${IFJ_COMPILER:-"$repo_dir/ifj26"}

make -C "$repo_dir"

tmp_code=$(mktemp)
trap 'rm -f "$tmp_code"' EXIT

"$compiler" < "$source_file" > "$tmp_code"
"$repo_dir/run_ic26int.sh" "$tmp_code"
