#!/bin/sh
# check-examples.sh: checks spec/examples/*.sc.
#
# 1. Retired-syntax lint (blocking). Fails if an example uses a form the spec has
#    removed. Patterns are listed below with the decision that retired them.
# 2. Prototype parse (informational). Runs experiments/prototype `safec --parse-only` on
#    each example. The prototype predates spec/grammar.md (Q114), so most examples
#    are expected to fail; results are reported but do not fail this script.
#    A full parse and type check of the examples needs a grammar.md-conformant
#    parser (see spec/todo.md).
#
# Usage: sh experiments/check-examples.sh   (from the repository root)

set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
EX="$ROOT/spec/examples"
SAFEC="$ROOT/experiments/prototype/build/safec"
status=0

echo "== retired-syntax lint =="
# pattern<TAB>reason
LINT='fn\(	function type spelled fn(...) -> R; use (A) -> R (rules F.2 #6)
quote\(	template form quote(...) {{ }} removed (Q99, Q110)
\{\{	template braces removed (Q110)
--dynamic	flag removed; use pragma(dynamic); (Q101)
own [A-Za-z_][A-Za-z0-9_]* \*	C-style owned pointer; use own(T) (FR-20.6)
gc [A-Za-z_][A-Za-z0-9_]* \*	C-style gc pointer; use gc(T) (FR-20.6)
as \[\]	array-to-slice cast removed; use a[..] (Q106)
as \^\[\]	array-to-slice cast removed; use ^a[..] (Q106)
Annex C	Annex C withdrawn; cite spec/grammar.md (Q114)
\][a-z0-9_]+\{	array literal [N]T{...} replaced by [e1, ..., eK] (Q164)
alloc_(own|zeroed)	owned allocation renamed: box(v), box_zeroed(T), try_box, try_box_zeroed (Q165)
alloc_gc|into_gc\(	GC allocation renamed: gc.new(v), gc.zeroed(T), gc.try_new(v), gc.from_box(p) (Q166)
safec-spec.md	stale document name; cite spec/language.md
TBD	examples must not carry TBD markers'
for f in "$EX"/*.sc; do
    echo "$LINT" | while IFS='	' read -r pat why; do
        if grep -nE -- "$pat" "$f" >/dev/null 2>&1; then
            grep -nE -- "$pat" "$f" | sed "s|^|  $(basename "$f"):|; s|\$|   <- $why|"
            echo FAIL > "$ROOT/.check-examples.fail"
        fi
    done
done
# Prefix capture list [x] (params) => ... (Q107): '[' ident list ']' then '(' at expression start.
for f in "$EX"/*.sc; do
    if grep -nE '(=|\(|,)[[:space:]]*\[[A-Za-z_&^, ]+\][[:space:]]*\(' "$f" >/dev/null; then
        grep -nE '(=|\(|,)[[:space:]]*\[[A-Za-z_&^, ]+\][[:space:]]*\(' "$f" \
            | sed "s|^|  $(basename "$f"):|; s|\$|   <- prefix capture list removed; use (params) use [..] (Q107)|"
        echo FAIL > "$ROOT/.check-examples.fail"
    fi
done
if [ -f "$ROOT/.check-examples.fail" ]; then
    rm -f "$ROOT/.check-examples.fail"
    echo "lint: FAIL"
    status=1
else
    echo "lint: ok"
fi

echo "== prototype parse (informational) =="
if [ ! -x "$SAFEC" ]; then
    echo "  prototype not built; run make -C experiments/prototype build"
else
    parsed=0
    total=0
    for f in "$EX"/*.sc; do
        total=$((total + 1))
        if "$SAFEC" --parse-only "$f" >/dev/null 2>&1; then
            parsed=$((parsed + 1))
            echo "  $(basename "$f"): parses"
        else
            msg=$("$SAFEC" --parse-only "$f" 2>&1 | head -1)
            echo "  $(basename "$f"): not accepted by prototype ($msg)"
        fi
    done
    echo "examples parsed by prototype: $parsed/$total"
fi

exit $status
