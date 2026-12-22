# Helpers for the emitted-C conformance cases (emit area, script mode).
#
#	em_case NAME   emit NAME.craft and compare the generated C with NAME.c
#
# The golden is the exact bytes `craft build --emit-only` writes.  It is
# captured with the bare source basename from the fixture directory, so every
# `#line` directive already carries a relative unit name and the temporary
# build directory's path never reaches the generated text.  Nothing is
# rewritten before the comparison: a golden that hid a path difference would
# hide a real one.  Instead the case fails loudly if the fixture directory or
# the build directory leaks into the output.
#
# UPDATE=1 (run.sh --update) rewrites NAME.c from the actual output.

. "$(dirname "$0")/../scripts/lib.sh"

em_case() {
    em_name=$1
    em_dir=$(cd "$(dirname "$0")" && pwd)
    em_craft=$(sc_craft)
    case $em_craft in
    /*) ;;
    *) em_craft=$(cd "$(dirname "$em_craft")" 2>/dev/null && pwd)/$(basename "$em_craft") ;;
    esac
    em_tmp=$(mktemp -d "${TMPDIR:-/tmp}/craft-emit.XXXXXX") || exit 2
    em_build=$em_tmp/build
    em_got=$em_tmp/$em_name.c
    em_golden=$em_dir/$em_name.c

    trap 'rm -rf "$em_tmp"' EXIT HUP INT TERM

    rc=0
    ( cd "$em_dir" && "$em_craft" build --emit-only \
        --build-dir "$em_build" "$em_name.craft" ) >"$em_tmp/dump" 2>"$em_tmp/err" || rc=$?
    if [ "$rc" -ne 0 ]; then
        printf 'FAIL emit/%s: craft build exited %d: %s\n' \
            "$em_name" "$rc" "$(tr '\n' ' ' <"$em_tmp/err")" >&2
        return 1
    fi
    if [ ! -s "$em_build/$em_name.c" ]; then
        printf 'FAIL emit/%s: no generated C at %s\n' \
            "$em_name" "$em_build/$em_name.c" >&2
        return 1
    fi
    cp "$em_build/$em_name.c" "$em_got" || return 1

    # An absolute source or build path in the golden would make it depend on
    # where the test ran.  Never normalise one away: fail the case.
    if grep -qF "$em_dir" "$em_got" || grep -qF "$em_tmp" "$em_got"; then
        printf 'FAIL emit/%s: generated C mentions an absolute path\n' \
            "$em_name" >&2
        grep -nF -e "$em_dir" -e "$em_tmp" "$em_got" >&2
        return 1
    fi

    if [ "${UPDATE:-0}" = 1 ]; then
        cp "$em_got" "$em_golden" || return 1
        printf 'PASS emit/%s (updated)\n' "$em_name"
        return 0
    fi
    if [ ! -f "$em_golden" ]; then
        printf 'FAIL emit/%s: missing golden %s\n' \
            "$em_name" "$(basename "$em_golden")" >&2
        return 1
    fi
    if ! cmp -s "$em_golden" "$em_got"; then
        printf 'FAIL emit/%s: golden mismatch\n' "$em_name" >&2
        diff -u "$em_golden" "$em_got" | sed -n '1,60p' >&2
        return 1
    fi
    printf 'PASS emit/%s\n' "$em_name"
    return 0
}
