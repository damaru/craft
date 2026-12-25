#!/bin/sh
# Verify all compiler/std/*.craft modules with `craft check` (direct check on
# each unit) and validate the early-draft + REVISIT-M7-RULES headers.
set -eu

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
CRAFT="$ROOT/compiler/build/craft"
STD_DIR="$ROOT/compiler/std"

# V1 modules that predate std-prototype-v2 (exempt from EARLY DRAFT check)
V1_MODS=" error.craft encoding.craft meta.craft target.craft "


MODS="
error.craft
encoding.craft
meta.craft
target.craft
convert.craft
mem.craft
rw.craft
fmt.craft
assert.craft
utf8.craft
cell.craft
slice.craft
hash.craft
num.craft
rand.craft
vec.craft
str.craft
map.craft
arena.craft
errobj.craft
path.craft
atomic.craft
rc.craft
sync.craft
setjmp.craft
math.craft
time.craft
io.craft
os.craft
fs.craft
process.craft
readline.craft
net.craft
cli.craft
log.craft
test.craft
dyn.craft
json.craft
poll.craft
proof.craft
regex.craft
"

checked=0
failed=0
tmp_out="/tmp/craft_std_out.$$"
trap 'rm -f "$tmp_out"' EXIT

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
            if ! grep -q "STATUS:" "$f"; then
                echo "FAIL [header]: $m missing 'STATUS:' banner" >&2
                failed=$((failed + 1))
            fi
            if ! grep -q "REVISIT-M7-RULES" "$f"; then
                echo "FAIL [header]: $m missing 'REVISIT-M7-RULES' section" >&2
                failed=$((failed + 1))
            fi
            ;;
    esac

    target="$f"

    if ! "$CRAFT" check "$target" > "$tmp_out" 2>&1; then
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
