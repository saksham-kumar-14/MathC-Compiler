#!/bin/sh
# Usage: tests/run_tests.sh [-u]
#   For each tests/NAME.txt:
#     - `a.out -cfg` must succeed (valid CFG, all jump targets patched)
#     - `a.out -run` stdout must equal tests/NAME.expected
#     - err_*.txt: `-run` must fail (exit 1) and stderr must contain the text in NAME.expected
#   - if clang is available, each test is also compiled with `a.out -llvm` + rt.c and must give
#     the same stdout / error text as the interpreter (checked at -O0 and -O2)
#   -u rewrites the .expected files from the current output (review the diff before committing).
cd "$(dirname "$0")/.." || exit 1
BIN=./a.out
[ -x "$BIN" ] || { echo "build first: make all"; exit 1; }
update=0; [ "$1" = "-u" ] && update=1
pass=0; fail=0
for src in tests/*.txt; do
    name=$(basename "$src" .txt)
    exp="tests/$name.expected"
    if ! $BIN -cfg "$src" >/dev/null 2>&1; then
        echo "FAIL $name (cfg check)"; fail=$((fail+1)); continue
    fi
    case "$name" in
    err_*)
        out=$($BIN -run "$src" 2>&1 >/dev/null); rc=$?
        [ $update = 1 ] && printf '%s\n' "$out" > "$exp"
        if [ $rc -ne 0 ] && [ "$out" = "$(cat "$exp")" ]; then
            echo "ok   $name"; pass=$((pass+1))
        else
            echo "FAIL $name (rc=$rc)"; echo "  got: $out"; fail=$((fail+1))
        fi ;;
    *)
        out=$($BIN -run "$src" 2>&1); rc=$?
        [ $update = 1 ] && printf '%s\n' "$out" > "$exp"
        if [ $rc -eq 0 ] && [ "$out" = "$(cat "$exp")" ]; then
            echo "ok   $name"; pass=$((pass+1))
        else
            echo "FAIL $name (rc=$rc)"
            printf '%s\n' "$out" | diff "$exp" - | head -10
            fail=$((fail+1))
        fi ;;
    esac
done

if command -v clang >/dev/null 2>&1; then
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' EXIT
    for src in tests/*.txt; do
        name=$(basename "$src" .txt)
        exp="tests/$name.expected"
        if ! $BIN -llvm "$src" > "$tmp/$name.ll" 2>"$tmp/$name.err"; then
            echo "FAIL llvm:$name (emit)"; head -3 "$tmp/$name.err"; fail=$((fail+1)); continue
        fi
        for opt in -O0 -O2; do
            if ! clang -w $opt "$tmp/$name.ll" rt.c -o "$tmp/$name.bin" 2>"$tmp/$name.err"; then
                echo "FAIL llvm$opt:$name (clang)"; head -3 "$tmp/$name.err"; fail=$((fail+1)); continue
            fi
            case "$name" in
            err_*) out=$("$tmp/$name.bin" 2>&1 >/dev/null); rc=$?; ok=$([ $rc -ne 0 ] && [ "$out" = "$(cat "$exp")" ] && echo 1) ;;
            *)     out=$("$tmp/$name.bin" 2>&1); rc=$?; ok=$([ $rc -eq 0 ] && [ "$out" = "$(cat "$exp")" ] && echo 1) ;;
            esac
            if [ "$ok" = 1 ]; then
                echo "ok   llvm$opt:$name"; pass=$((pass+1))
            else
                echo "FAIL llvm$opt:$name (rc=$rc)"
                printf '%s\n' "$out" | diff "$exp" - | head -10
                fail=$((fail+1))
            fi
        done
    done
else
    echo "(clang not found, skipping LLVM tests)"
fi
echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
