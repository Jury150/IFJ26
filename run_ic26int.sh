#!/usr/bin/env bash
set -u

if [[ $# -ne 1 ]]; then
    printf 'Pouzitie: %s subor.ifjcode\n' "${0##*/}" >&2
    exit 64
fi

program=$1
if [[ ! -f "$program" || ! -r "$program" ]]; then
    printf 'Subor sa neda precitat: %s\n' "$program" >&2
    exit 66
fi

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
interpreter=${IC26INT:-"$repo_dir/ic26int-linux-x86_64"}
if [[ ! -x "$interpreter" ]]; then
    printf 'Interpreter sa neda spustit: %s\nSkontroluj, ci ma pravo na spustenie.\n' \
        "$interpreter" >&2
    exit 69
fi

exec "$interpreter" "$program"
