# Helpers for the tests/stdlib script-mode area (ISS-688, std-prototype p02).
#
# Sourced by every tests/stdlib/*.sh case; sources tests/scripts/lib.sh for
# sc_craft, sc_scratch, sc_cmd, sc_need_craft and SC_TIMEOUT.
#
#   std_case NAME FIXTURE [OPTIONS...]
#
# Builds FIXTURE with `craft build` (no -I flags; the standard library is
# reached by its toolchain `std/...` spelling), runs the program, and checks
# the result.  Options:
#
#   --exit N        expected exit status (default 0)
#   --out TEXT      exact stdout (one trailing newline tolerated)
#   --err TEXT      exact stderr
#   --out-has TEXT  stdout must contain TEXT
#   --err-has TEXT  stderr must contain TEXT
#   --trap          expect a trap: exit 134 and a `trap:` stderr line
#   --stdin TEXT    feed TEXT on stdin when running the program
#   -- FLAGS        extra craft build flags (word-split) before the fixture
#
# Prints PASS NAME on success; on failure prints FAIL NAME: reason and the
# program's stdout/stderr, and returns non-zero.

set -u

STD_DIR=$(cd "$(dirname "$0")" && pwd)
. "$STD_DIR/../scripts/lib.sh"

std_case() {
    if [ "$#" -lt 2 ]; then
        printf 'std_case: usage: std_case NAME FIXTURE [OPTIONS...]\n' >&2
        return 2
    fi
    sc_name=$1
    sc_fixture=$2
    shift 2
    sc_want_exit=0
    sc_want_out=
    sc_have_out=0
    sc_want_err=
    sc_have_err=0
    sc_out_has=
    sc_err_has=
    sc_trap=0
    sc_want_stdin=
    sc_have_stdin=0
    sc_flags=
    while [ "$#" -gt 0 ]; do
        case $1 in
        --exit)
            [ "$#" -ge 2 ] || { printf 'std_case: --exit needs a value\n' >&2; return 2; }
            sc_want_exit=$2
            shift 2
            ;;
        --out)
            [ "$#" -ge 2 ] || { printf 'std_case: --out needs a value\n' >&2; return 2; }
            sc_want_out=$2
            sc_have_out=1
            shift 2
            ;;
        --err)
            [ "$#" -ge 2 ] || { printf 'std_case: --err needs a value\n' >&2; return 2; }
            sc_want_err=$2
            sc_have_err=1
            shift 2
            ;;
        --out-has)
            [ "$#" -ge 2 ] || { printf 'std_case: --out-has needs a value\n' >&2; return 2; }
            sc_out_has=$2
            shift 2
            ;;
        --err-has)
            [ "$#" -ge 2 ] || { printf 'std_case: --err-has needs a value\n' >&2; return 2; }
            sc_err_has=$2
            shift 2
            ;;
        --trap)
            # A trap is abort(): exit 134, and the stderr line names the trap.
            sc_trap=1
            sc_want_exit=134
            shift
            ;;
        --stdin)
            [ "$#" -ge 2 ] || { printf 'std_case: --stdin needs a value\n' >&2; return 2; }
            sc_want_stdin=$2
            sc_have_stdin=1
            shift 2
            ;;
        --)
            shift
            sc_flags=$*
            break
            ;;
        *)
            printf 'std_case: unknown option %s\n' "$1" >&2
            return 2
            ;;
        esac
    done

    sc_bin=$(sc_craft)
    if [ ! -x "$sc_bin" ]; then
        printf 'FAIL %s: no craft binary at %s (run: make -C compiler)\n' \
            "$sc_name" "$sc_bin" >&2
        return 2
    fi
    sc_tmp=$(sc_scratch "stdlib-$sc_name") || return 2
    sc_rc=0
    sc_dir_flag=--build-dir
    if [ "${STD_USE_OUT_DIR:-0}" = 1 ]; then
        sc_dir_flag=--out-dir
    fi
    # No -I: include(std/...) resolves against the toolchain std directory.
    # shellcheck disable=SC2086
    sc_cmd "$SC_TIMEOUT" "$sc_bin" build --sci-dir "$sc_tmp/sci" \
        "$sc_dir_flag" "$sc_tmp/build" $sc_flags "$sc_fixture" -o "$sc_tmp/prog" \
        >"$sc_tmp/build.out" 2>"$sc_tmp/build.err" || sc_rc=$?
    if [ "$sc_rc" -ne 0 ]; then
        printf 'FAIL %s: craft build exited %s: %s\n' "$sc_name" "$sc_rc" \
            "$(tr '\n' ' ' <"$sc_tmp/build.err")" >&2
        rm -rf "$sc_tmp"
        return 1
    fi
    if [ ! -x "$sc_tmp/prog" ]; then
        printf 'FAIL %s: build produced no program\n' "$sc_name" >&2
        rm -rf "$sc_tmp"
        return 1
    fi

    sc_rc=0
    if [ "$sc_have_stdin" = 1 ]; then
        printf '%s' "$sc_want_stdin" > "$sc_tmp/stdin"
        sc_cmd "${STD_RUN_TIMEOUT:-30}" "$sc_tmp/prog" <"$sc_tmp/stdin" \
            >"$sc_tmp/run.out" 2>"$sc_tmp/run.err" || sc_rc=$?
    else
        sc_cmd "${STD_RUN_TIMEOUT:-30}" "$sc_tmp/prog" \
            >"$sc_tmp/run.out" 2>"$sc_tmp/run.err" || sc_rc=$?
    fi

    sc_fail=0
    sc_why=
    if [ "$sc_rc" -ne "$sc_want_exit" ]; then
        sc_fail=1
        sc_why="$sc_why
  exit $sc_rc, wanted $sc_want_exit"
    fi
    if [ "$sc_trap" = 1 ] && ! grep -q 'trap:' "$sc_tmp/run.err"; then
        sc_fail=1
        sc_why="$sc_why
  stderr has no trap: line"
    fi
    if [ "$sc_have_out" = 1 ]; then
        sc_got=$(cat "$sc_tmp/run.out")
        if [ "$sc_got" != "$sc_want_out" ]; then
            sc_fail=1
            sc_why="$sc_why
  stdout [$sc_got], wanted [$sc_want_out]"
        fi
    fi
    if [ "$sc_have_err" = 1 ]; then
        sc_got=$(cat "$sc_tmp/run.err")
        if [ "$sc_got" != "$sc_want_err" ]; then
            sc_fail=1
            sc_why="$sc_why
  stderr [$sc_got], wanted [$sc_want_err]"
        fi
    fi
    if [ -n "$sc_out_has" ] && ! grep -qF -- "$sc_out_has" "$sc_tmp/run.out"; then
        sc_fail=1
        sc_why="$sc_why
  stdout has no [$sc_out_has]"
    fi
    if [ -n "$sc_err_has" ] && ! grep -qF -- "$sc_err_has" "$sc_tmp/run.err"; then
        sc_fail=1
        sc_why="$sc_why
  stderr has no [$sc_err_has]"
    fi

    if [ "$sc_fail" -eq 0 ]; then
        printf 'PASS %s\n' "$sc_name"
    else
        printf 'FAIL %s:%s\n' "$sc_name" "$sc_why" >&2
        printf '  stdout: %s\n' "$(tr '\n' ' ' <"$sc_tmp/run.out")" >&2
        printf '  stderr: %s\n' "$(tr '\n' ' ' <"$sc_tmp/run.err")" >&2
    fi
    rm -rf "$sc_tmp"
    return "$sc_fail"
}
