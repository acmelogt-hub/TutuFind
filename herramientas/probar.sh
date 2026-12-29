#!/bin/sh
# Builds the program as plain Rust (herramientas/a_rust.py) and compares its output on each
# ejemplos/X.html with ejemplos/X.esperado.txt. Also checks the exit codes on bad arguments.
# Usage: herramientas/probar.sh   (from anywhere; needs python3 and rustc)
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

python3 -I "$root/herramientas/a_rust.py" "$root/src/main.rt" -o "$work/raw.rs"
sed -e 's/^use std::env;/use rattle_shim::env;/' \
    -e 's/^use std::io::{self, Read};/use rattle_shim::io::{self, Read};/' \
    -e 's/^fn main() -> u8/fn rattle_main() -> u8/' \
    "$work/raw.rs" > "$work/main.rs"
cat "$root/herramientas/shim.rs" >> "$work/main.rs"
rustc -O --edition 2021 -A unused -o "$work/texto" "$work/main.rs"

failed=0
for html in "$root"/ejemplos/*.html; do
    name=$(basename "$html" .html)
    expected="$root/ejemplos/$name.esperado.txt"
    if "$work/texto" "$html" > "$work/$name.txt" && cmp -s "$work/$name.txt" "$expected"; then
        echo "ok    $name"
    else
        echo "FALLA $name"
        diff "$expected" "$work/$name.txt" || true
        failed=1
    fi
done

check_exit() {
    wanted=$1
    shift
    set +e
    "$work/texto" "$@" > /dev/null 2> "$work/stderr"
    got=$?
    set -e
    if [ "$got" = "$wanted" ] && [ -s "$work/stderr" ]; then
        echo "ok    salida $wanted: $(cat "$work/stderr")"
    else
        echo "FALLA salida $got (se esperaba $wanted, con mensaje en stderr)"
        failed=1
    fi
}
check_exit 2
check_exit 1 "$root/ejemplos/no-existe.html"

exit $failed
