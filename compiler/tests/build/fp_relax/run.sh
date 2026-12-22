#!/bin/sh
# Q203: a relaxed unit (`pragma(fp(contract))` or `pragma(fp(reassoc))`) is
# compiled with the driver-owned relaxed flag set for its compiler family,
# its generic instances go to FILE.strict.c compiled with the strict flags,
# its configuration hash differs from the strict build, and the build report
# lists the relaxed flags.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-fprelax.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

pass=0
fail=0
ok() { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); printf 'FAIL fp_relax %s: %s\n' "$1" "$2"; }

if [ ! -x "$CRAFT" ]; then
    printf 'fp_relax: no craft binary at %s (run: make -C compiler)\n' "$CRAFT" >&2
    exit 2
fi

# A cc wrapper that records each command line before running the real cc.
cat > "$TMP/ccwrap" <<'WRAP'
#!/bin/sh
printf '%s\n' "$*" >> "${CCLOG:?}"
exec cc "$@"
WRAP
chmod +x "$TMP/ccwrap"

run_unit() { # run_unit NAME: compile NAME.craft to C with --strict-c and record the cc lines
    _u=$1
    rm -rf "$TMP/out_$_u" "$TMP/sci_$_u"
    mkdir -p "$TMP/out_$_u" "$TMP/sci_$_u"
    CCLOG="$TMP/log_$_u" timeout "$TIMEOUT" "$CRAFT" compile --emit-c --strict-c \
        --sci-dir "$TMP/sci_$_u" --cc "$TMP/ccwrap" \
        --report="$TMP/rep_$_u" --out-dir "$TMP/out_$_u" "$HERE/$_u.craft" \
        >"$TMP/o_$_u" 2>"$TMP/e_$_u"
    _rc=$?
    if [ "$_rc" != 0 ]; then
        bad "$_u compile" "exit $_rc: $(tr '\n' ' ' <"$TMP/e_$_u") $(tr '\n' ' ' <"$TMP/o_$_u")"
        return 1
    fi
    return 0
}

# --- contract: relaxed contract set, strict generic file, FP_CONTRACT ON ---
if run_unit contract; then
    if grep -q -- '-ffp-contract=fast' "$TMP/log_contract" &&
       grep -q -- 'contract.c\.chk.o' "$TMP/log_contract"; then
        ok
    else
        bad "contract cc line" "$(tr '\n' ' ' <"$TMP/log_contract")"
    fi
    if [ -f "$TMP/out_contract/contract.strict.c" ] &&
       grep -q -- '-ffp-contract=off' "$TMP/log_contract" &&
       grep -q -- 'contract.strict.c' "$TMP/log_contract"; then
        ok
    else
        bad "contract strict file" "$(ls "$TMP/out_contract"; tr '\n' ' ' <"$TMP/log_contract")"
    fi
    if head -1 "$TMP/out_contract/contract.c" | grep -q 'FP_CONTRACT ON' &&
       head -1 "$TMP/out_contract/contract.strict.c" | grep -q 'FP_CONTRACT OFF'; then
        ok
    else
        bad "contract pragma" "$(head -1 "$TMP/out_contract/contract.c") / $(head -1 "$TMP/out_contract/contract.strict.c")"
    fi
    if grep -q 'relaxed unit=.*contract.craft mode=contract flags=-ffp-contract=fast' "$TMP/rep_contract"; then
        ok
    else
        bad "contract report" "$(grep -n relaxed "$TMP/rep_contract" | tr '\n' ' ')"
    fi
fi

# --- reassoc: the full relaxed set, strict generic file, hash differs ------
if run_unit reassoc; then
    if grep -q -- '-ffp-contract=fast -fassociative-math -fno-signed-zeros -fno-trapping-math' \
        "$TMP/log_reassoc"; then
        ok
    else
        bad "reassoc cc line" "$(tr '\n' ' ' <"$TMP/log_reassoc")"
    fi
    if [ -f "$TMP/out_reassoc/reassoc.strict.c" ] &&
       grep -q -- 'reassoc.strict.c' "$TMP/log_reassoc"; then
        ok
    else
        bad "reassoc strict file" "$(ls "$TMP/out_reassoc")"
    fi
    if grep -q 'relaxed unit=.*reassoc.craft mode=reassoc flags=-ffp-contract=fast -fassociative-math -fno-signed-zeros -fno-trapping-math' \
        "$TMP/rep_reassoc"; then
        ok
    else
        bad "reassoc report" "$(grep -n relaxed "$TMP/rep_reassoc" | tr '\n' ' ')"
    fi
fi

# --- strict build: strict flags only, no second file, different hash -------
if run_unit strict; then
    if grep -q -- '-ffp-contract=off' "$TMP/log_strict" &&
       ! grep -q -- '-ffp-contract=fast' "$TMP/log_strict" &&
       [ ! -e "$TMP/out_strict/strict.strict.c" ]; then
        ok
    else
        bad "strict flags" "$(tr '\n' ' ' <"$TMP/log_strict")"
    fi
    s_strict=$(find "$TMP/sci_strict" -name strict.crafti | head -n 1)
    s_contract=$(find "$TMP/sci_contract" -name contract.crafti | head -n 1)
    if [ -n "$s_strict" ] && [ -n "$s_contract" ] &&
       grep -q 'fp-flags.*fp=strict' "$s_strict" &&
       grep -q 'fp-flags.*fp=contract' "$s_contract" &&
       ! grep -q "$(grep -o '(hash "[0-9a-f]*")' "$s_strict" | head -n 1)" \
           "$s_contract"; then
        ok
    else
        bad "configuration hash" "$(grep -h 'fp-flags\|config (hash' "$s_strict" "$s_contract" 2>/dev/null | tr '\n' ' ')"
    fi
fi

printf 'fp_relax: %d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
