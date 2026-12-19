#!/bin/sh
# Verify all compiler/std/*.sc modules with `safec check` and validate
# v2 early-draft + REVISIT-M7-RULES header conventions.
set -eu

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
SAFEC="$ROOT/compiler/build/safec"
STD_DIR="$ROOT/compiler/std"

# V1 modules that predate std-prototype-v2 (exempt from EARLY DRAFT check)
V1_MODS=" error.sc encoding.sc meta.sc target.sc "
# Compiler-provided units must be checked via `include(std/...)` so m->provided=true
PROVIDED_MODS=" meta.sc target.sc setjmp.sc "

MODS="
error.sc
encoding.sc
meta.sc
target.sc
mem.sc
rw.sc
fmt.sc
assert.sc
utf8.sc
cell.sc
slice.sc
hash.sc
num.sc
rand.sc
vec.sc
str.sc
map.sc
arena.sc
errobj.sc
path.sc
atomic.sc
rc.sc
sync.sc
setjmp.sc
math.sc
time.sc
io.sc
os.sc
fs.sc
process.sc
net.sc
cli.sc
log.sc
test.sc
dyn.sc
json.sc
"

checked=0
failed=0
tmp_imp="/tmp/safec_std_imp.$$.sc"
tmp_out="/tmp/safec_std_out.$$"
trap 'rm -f "$tmp_imp" "$tmp_out"' EXIT

for m in $MODS; do
    f="$STD_DIR/$m"
    if [ ! -f "$f" ]; then
        continue
    fi
    checked=$((checked + 1))

    # Enforce mandatory header conventions on v2 modules
    case "$V1_MODS" in
        *" $m "*) ;;
        *)
            if ! grep -q "STATUS: EARLY DRAFT" "$f"; then
                echo "FAIL [header]: $m missing 'STATUS: EARLY DRAFT' banner" >&2
                failed=$((failed + 1))
            fi
            if ! grep -q "REVISIT-M7-RULES" "$f"; then
                echo "FAIL [header]: $m missing 'REVISIT-M7-RULES' section" >&2
                failed=$((failed + 1))
            fi
            ;;
    esac

    case "$PROVIDED_MODS" in
        *" $m "*)
            printf 'use _u = include(std/%s);\npub fn _ok() -> void { }\n' "$m" > "$tmp_imp"
            target="$tmp_imp"
            ;;
        *)
            target="$f"
            ;;
    esac

    if ! "$SAFEC" check "$target" > "$tmp_out" 2>&1; then
        echo "FAIL [check]: $m" >&2
        cat "$tmp_out" >&2
        failed=$((failed + 1))
    else
        echo "OK   $m"
    fi
done

echo "---"
echo "Checked $checked stdlib module(s); $failed failure(s)."
[ "$failed" -eq 0 ]
