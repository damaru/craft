#!/bin/sh
# probe-batch.sh START COUNT — mechanical probe of a sorted clang-c slice.
#
# For each test it runs, with every command under a 60 s timeout:
#   parse, check, AST dump, HIR dump, C emit, build, run.
# Goldens and error logs land in build/<name>.*.
# Prints one tab-separated line per test, ending with the run exit status
# ("-" when the program was not built). Use this instead of ad-hoc loops:
# batch 1 was lost to an awk `while` loop that never advanced.
set -u
AREA=$(cd "$(dirname "$0")" && pwd)
CRAFT=${CRAFT:-/home/damaru/Projects/craft/compiler/build/craft}
START=${1:-1}
COUNT=${2:-20}
END=$((START + COUNT - 1))
mkdir -p "$AREA/build" "$AREA/build/emitted"

ls "$AREA"/ok_*.craft | sort | sed -n "${START},${END}p" | while IFS= read -r f; do
    n=$(basename "$f" .sc)
    o=$AREA/build/$n
    timeout 60 "$CRAFT" --parse-only "$f" >/dev/null 2>"$o.parse.err"; p=$?
    timeout 60 "$CRAFT" check "$f" >/dev/null 2>"$o.check.err"; c=$?
    timeout 60 "$CRAFT" --dump-ast "$f" >"$o.ast" 2>"$o.ast.err"; a=$?
    timeout 60 "$CRAFT" check --dump-hir - "$f" >"$o.hir" 2>"$o.hir.err"; h=$?
    ( cd "$AREA" && timeout 60 "$CRAFT" build "$n.craft" --emit-only \
        --out-dir "$AREA/build/emitted" >"$o.emit.path" 2>"$o.emit.err" ); e=$?
    cpath=$(sed -n '1p' "$o.emit.path" 2>/dev/null)
    case $cpath in
    "") ;;
    /*) ;;
    *) cpath=$AREA/$cpath ;;
    esac
    if [ -n "$cpath" ] && [ "$cpath" != "$o.c" ] && [ -f "$cpath" ]; then
        cp "$cpath" "$o.c"
    fi
    timeout 60 "$CRAFT" build "$f" -o "$o.bin" >/dev/null 2>"$o.build.err"; b=$?
    r=-
    if [ "$b" -eq 0 ] && [ -x "$o.bin" ]; then
        ( cd "$AREA/build" && timeout 60 "./$n.bin" >"$o.out" 2>"$o.run.err" ); r=$?
    fi
    printf '%s\n' "parse=$p check=$c ast=$a hir=$h emit=$e build=$b run=$r" >"$o.status"
    printf '%s\tparse=%s check=%s ast=%s hir=%s emit=%s build=%s run=%s\n' \
        "$n" "$p" "$c" "$a" "$h" "$e" "$b" "$r"
done
