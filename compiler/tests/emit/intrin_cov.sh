#!/bin/sh
# intrin_cov (M6c2 i02): coverage check for run-time intrinsic emitters.
#
# Lists every run-time intrinsic declaration of prelude/*.sc, std/setjmp.sc and
# the run-time parts of std/target.sc (skipping compile-time-only entries such
# as meta.* and the comptime builtins), and fails when an intrinsic has no
# entry in intrin_find's group table or no registered emitter.
#
# Exit status: 0 if every intrinsic is covered, 1 otherwise.

set -u

. "$(dirname "$0")/lib.sh"

# SC_ROOT is the compiler root (tests/emit -> tests -> compiler).
SRC="$SC_ROOT/src"
PRELUDE="$SC_ROOT/prelude"

# Enumerate run-time intrinsic declarations as: <unit-basename>\t<name>
decls=$(mktemp "${TMPDIR:-/tmp}/safec-intrin-decls.XXXXXX") || exit 2
trap 'rm -f "$decls"' EXIT HUP INT TERM

awk '
function strip(s) { sub(/^[ \t]+/, "", s); sub(/[ \t]+$/, "", s); return s }
{
    raw = $0
    line = strip(raw)
    if (line == "") next
    if (line ~ /^\/\//) next
    if (line !~ /^pub[ \t]+(unsafe[ \t]+|comptime[ \t]+)?fn[ \t]+/) next
    if (line !~ /;[ \t]*$/) next
    if (line ~ /comptime[ \t]+fn/) next

    body = line
    sub(/^pub[ \t]+(unsafe|comptime)[ \t]+fn[ \t]+/, "", body)
    sub(/^pub[ \t]+fn[ \t]+/, "", body)

    # associated / qualified name: Head(generics).method or head.method
    name = ""
    if (match(body, /\)\./)) {
        head = body
        sub(/\).*/, "", head)
        sub(/\(.*/, "", head)
        rest = body
        sub(/.*\)\./, "", rest)
        method = rest
        sub(/\(.*/, "", method)
        name = head "." method
    } else {
        before = body
        sub(/\(.*/, "", before)
        name = before
    }
    gsub(/[ \t]+/, "", name)
    if (name == "") next

    # compile-time-only builtins that are not comptime fn spellings
    if (name == "error" || name == "eval" || name == "file" || name == "line")
        next

    # unit name is the source basename
    unit = FILENAME
    sub(/.*\//, "", unit)
    print unit "\t" name
}
' "$PRELUDE"/*.sc "$SC_ROOT/std/setjmp.sc" "$SC_ROOT/std/target.sc" > "$decls"

total=0
missing=0
while IFS="$(printf '\t')" read -r unit name; do
    [ -z "$unit" ] && continue
    total=$((total + 1))

    # Look for an intrin_groups/IntrinDef entry carrying both this unit and name.
    entry_line=$(grep -R --include='*.c' --include='*.h' -h -F "\"$unit\"" "$SRC" 2>/dev/null | grep -F "\"$name\"" | head -n 1)

    has_entry=0
    has_emit=0
    if [ -n "$entry_line" ]; then
        has_entry=1
        case "$entry_line" in
            *NULL*) ;;
            *) has_emit=1 ;;
        esac
    fi

    # Registered emitters (M9 and friends) are wired through intrin_register_emit.
    in_id=$(grep -F "\"$name\"" "$SRC/sir/intrin.def" 2>/dev/null | sed -E 's/.*IN\("[^"]*",[[:space:]]*([A-Za-z0-9_]+).*/\1/' | head -n 1)
    if [ -n "$in_id" ]; then
        if grep -R --include='*.c' -F "intrin_register_emit($in_id" "$SRC" 2>/dev/null | grep -q .; then
            has_emit=1
        fi
    fi

    if [ "$has_entry" -eq 1 ] && [ "$has_emit" -eq 1 ]; then
        printf 'ok %s:%s\n' "$unit" "$name"
    else
        missing=$((missing + 1))
        why=""
        [ "$has_entry" -eq 0 ] && why="no intrin_find entry"
        if [ "$has_entry" -eq 1 ] && [ "$has_emit" -eq 0 ]; then
            [ -n "$why" ] && why="$why, "
            why="${why}no registered emitter"
        fi
        [ -z "$why" ] && why="no registered emitter"
        printf 'MISSING %s:%s (%s)\n' "$unit" "$name" "$why" >&2
    fi
done < "$decls"

printf 'intrin_cov: %d intrinsics, %d missing\n' "$total" "$missing"
if [ "$missing" -ne 0 ]; then
    exit 1
fi
exit 0
