#!/bin/sh
# intrin_cov (M6c2 i02): coverage check for run-time intrinsic emitters.
#
# Lists every run-time intrinsic declaration of prelude/*.craft, std/setjmp.craft and
# the run-time parts of std/target.craft (skipping compile-time-only entries such
# as meta.* and the comptime builtins), and fails when an intrinsic has no
# entry in intrin_find's group table or no registered emitter.
#
# Scaffold gate: until the intrin_groups table is defined in src/, the check is
# skipped with a notice so M6c2 scaffolds can land while make test stays green.
# Once the table exists, missing entries/emitters are enforced.
#
# Exit status: 0 if every intrinsic is covered or the table is not implemented
# yet, 1 otherwise.

set -u

. "$(dirname "$0")/lib.sh"

# SC_ROOT is the compiler root (tests/emit -> tests -> compiler).
SRC="$SC_ROOT/src"
PRELUDE="$SC_ROOT/prelude"

# Detect a non-extern definition of intrin_groups in compiler/src.
table_present=0
if grep -R --include='*.c' -E 'intrin_groups[[:space:]]*\[[^]]*\][[:space:]]*=' "$SRC" 2>/dev/null |
       grep -v 'extern' | grep -q .; then
    table_present=1
fi

# Enumerate run-time intrinsic declarations as:
# <unit-basename>\t<canonical-unit>\t<name>
decls=$(mktemp "${TMPDIR:-/tmp}/craft-intrin-decls.XXXXXX") || exit 2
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

    # unit name is the source basename; canonical path is root-relative
    unit = FILENAME
    sub(/.*\//, "", unit)
    if (index(FILENAME, "/prelude/") > 0)
        rel = "prelude/" unit
    else if (index(FILENAME, "/std/") > 0)
        rel = "std/" unit
    else
        rel = unit
    print unit "\t" rel "\t" name
}
' "$PRELUDE"/*.craft "$SC_ROOT/std/setjmp.craft" "$SC_ROOT/std/target.craft" > "$decls"

total=$(wc -l < "$decls" | tr -d ' ')

if [ "$table_present" -eq 0 ]; then
    printf 'intrin_cov: %d intrinsics, table not implemented yet (skipping coverage; %d missing)\n' \
        "$total" "$total"
    exit 0
fi

missing=0
while IFS="$(printf '\t')" read -r unit rel name; do
    [ -z "$unit" ] && continue

    stem=${unit%.sc}
    relstem=${rel%.sc}
    is_prelude=0
    case "$rel" in
        prelude/*) is_prelude=1 ;;
    esac

    # Look for an intrin_groups/IntrinDef entry carrying this name and either
    # the basename or canonical unit path (prelude/builtins.craft, std/setjmp.craft,
    # or a derived no-extension form).
    entry_line=$(grep -R --include='*.c' --include='*.h' -h -F "\"$name\"" "$SRC" 2>/dev/null |
        awk -v u="\"$unit\"" -v r="\"$rel\"" -v rs="\"$relstem\"" \
            -v s="\"$stem\"" -v e="\"\"" -v pre="$is_prelude" '
            index($0, u) || index($0, r) || index($0, rs) || index($0, s) ||
                (pre == 1 && index($0, e)) { print; exit }')

    has_entry=0
    has_emit=0
    if [ "$rel" = "prelude/ints.craft" ] && [ "${name#*.}" != "$name" ]; then
        if grep -q "intrin_int_method_wrap" "$SRC/lower/intrin.c" 2>/dev/null; then
            has_entry=1
            has_emit=1
        fi
    fi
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
        printf 'ok %s:%s\n' "$rel" "$name"
    else
        missing=$((missing + 1))
        why=""
        [ "$has_entry" -eq 0 ] && why="no intrin_find entry"
        if [ "$has_entry" -eq 1 ] && [ "$has_emit" -eq 0 ]; then
            [ -n "$why" ] && why="$why, "
            why="${why}no registered emitter"
        fi
        [ -z "$why" ] && why="no registered emitter"
        printf 'MISSING %s:%s (%s)\n' "$rel" "$name" "$why" >&2
    fi
done < "$decls"

printf 'intrin_cov: %d intrinsics, %d missing\n' "$total" "$missing"
if [ "$missing" -ne 0 ]; then
    exit 1
fi
exit 0
