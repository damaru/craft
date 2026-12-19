# mode.sh -- safec command lines per test mode (testing.md 9 and 11).
#
# Sourced by tests/lib/one.sh; POSIX sh only (no arrays, local, [[ ]]).
# set -u safe: every variable read has a default.
#
#   mode_exec MODE SRC TMP [FLAGS...]
#
# MODE is one of parse, check, typeck, borrowck, compile, run (anything
# else: message on stderr, return 2). SRC is the test source file. FLAGS
# are extra safec flags from the // flags: directive, already word-split
# by the caller.
#
# Writes in TMP:
#   c.out   stdout of the safec run (NDJSON, or dump text for // dump:)
#   c.err   stderr of the safec run
#   c.rc    exit status of the safec run (compile mode: made non-zero if
#           the generated C fails the C-compiler check)
#   run also writes p.out, p.err, p.rc (program stdout/stderr/status)
#           and p.stdin (the program's input lines).
#   cmd     the exact safec (and C compiler) command lines, for -v output
#   sci/    the test's private interface directory (--sci-dir)
#
# The parsed test header is read from TMP/hdr (KEY<TAB>VALUE lines).
# Keys used: dump (kind), args (program arguments, word-split),
#            stdin (repeatable; each value is one input line, an empty
#            value is one empty line).
# The safec binary is ${SAFEC:-build/safec}; a relative path that is not
# executable from the current directory is retried as
# $(dirname "$0")/../../$SAFEC before being reported as missing.

mode_exec() {
    if [ $# -lt 3 ]; then
        printf 'mode_exec: usage: mode_exec MODE SRC TMP [FLAGS...]\n' >&2
        return 2
    fi
    me_mode=$1
    me_src=$2
    me_tmp=$3
    shift 3
    me_hdr=$me_tmp/hdr
    me_safec=${SAFEC:-build/safec}
    me_cc=${CC:-cc}
    me_cflags=${SAFEC_CFLAGS:-}
    # Every test writes its interfaces into its own directory.  By default
    # safec writes an imported unit's `.sci` beside that unit's source, so
    # parallel tests share `compiler/std/meta.sc`, `compiler/std/target.sc`
    # and `tests/lib/std/str.sc` through one truncating fopen: one test
    # rebuilding while another reads corrupts the reader (or swaps the
    # configuration `--ptr-bits` selects).  `--sci-dir` keeps each test's
    # writes private.  The mirror is deep enough that the `../../std/...`
    # includes used by the fixtures stay inside the test's temp directory.
    me_sci=$me_tmp/sci/p/r/i/v/a/t/e
    mkdir -p "$me_sci" || return 2
    # An interface a fixture ships beside its source (tests/sci/
    # err_malformed/dep.sci) must still be visible to the compiler.
    me_tdir=$(dirname "$me_src")
    for me_f in "$me_tdir"/*.sci; do
        [ -f "$me_f" ] || continue
        cp "$me_f" "$me_sci/$(basename "$me_f")" || return 2
    done
    : > "$me_tmp/cmd"
    # Directory tests are passed to safec as -I so units may use each other.
    # The option and its directory are prepended to "$@" as two separate
    # words rather than kept in one string: a repository path with a space in
    # it must reach safec as one argument (a split path made `safec` report
    # "cannot read ci" and the whole module area fail).
    case $me_src in
    */main.sc) set -- -I "$(dirname "$me_src")" "$@" ;;
    esac

    # Record a command line for the -v failure block.  one.sh's temp dir is
    # the only place it goes; it never changes what runs.
    me_log() {
        me_l=$1
        shift
        {
            printf 'cwd: %s\n' "$PWD"
            printf '%s' "$me_l"
            for me_a in "$@"; do
                printf " '%s'" "$(printf '%s' "$me_a" | sed "s/'/'\\\\''/g")"
            done
            printf '\n'
        } >> "$me_tmp/cmd"
    }

    case $me_mode in
    parse|check|typeck|borrowck|compile|run|proof|judge) ;;
    *)
        printf 'mode_exec: unknown mode %s\n' "$me_mode" >&2
        return 2
        ;;
    esac

    # Resolve a relative safec path that does not work from the cwd.
    case $me_safec in
    /*) ;;
    *)
        if [ ! -x "$me_safec" ] && ! command -v "$me_safec" >/dev/null 2>&1
        then
            me_alt=$(dirname "$0")/../../$me_safec
            if [ -x "$me_alt" ]; then
                me_safec=$me_alt
            fi
        fi
        ;;
    esac

    # Missing binary: record it in the test's files, do not abort.
    if [ ! -x "$me_safec" ] && ! command -v "$me_safec" >/dev/null 2>&1
    then
        : > "$me_tmp/c.out"
        printf 'mode_exec: safec not found: %s\n' "$me_safec" > "$me_tmp/c.err"
        printf '127\n' > "$me_tmp/c.rc"
        return 1
    fi

    # Header keys (TMP/hdr may be absent).
    me_dump=
    me_args=
    if [ -f "$me_hdr" ]; then
        me_dump=$(awk -F'\t' '$1=="dump"{print $2; exit}' "$me_hdr")
        me_args=$(awk -F'\t' '$1=="args"{print $2}' "$me_hdr")
    fi

    if [ -n "$me_dump" ]; then
        # // dump: KIND -- plain dump output, never --json.  Run from the
        # source directory with the bare file name so a dump that records
        # the unit path (e.g. --dump-sci) stays free of absolute paths and
        # independent of the caller's working directory.
        me_bin=$me_safec
        # The typed HIR dump is produced by the checker and goes to stdout
        # (`--dump-hir -`).  M5's three plain-text dumps also belong to the
        # checker and take the `check` command explicitly:
        # `--dump-sir` (SIR), `--explain-drops` (drop list, `// dump: drops`)
        # and `--dump-facts` (M7 events).  Every other dump keeps the
        # historical bare form, because `--dump-sci` belongs to compile and
        # the runner's own fixtures drive a fake compiler that expects no
        # command at all.
        case $me_dump in
        hir)   me_cmd='check --dump-hir -' ;;
        sir)   me_cmd='check --dump-sir' ;;
        drops) me_cmd='check --explain-drops' ;;
        facts) me_cmd='check --dump-facts' ;;
        *)     me_cmd= ;;
        esac
        case $me_bin in
        */*) me_bin=$(cd "$(dirname "$me_bin")" && pwd)/$(basename "$me_bin") ;;
        *) me_bin=$(command -v "$me_bin" 2>/dev/null || printf '%s' "$me_bin") ;;
        esac
        (
            cd "$(dirname "$me_src")" || exit 1
            if [ -n "$me_cmd" ]; then
                me_log "$me_bin" $me_cmd --sci-dir="$me_sci" "$@" \
                    "$(basename "$me_src")"
                # shellcheck disable=SC2086
                "$me_bin" $me_cmd --sci-dir="$me_sci" "$@" "$(basename "$me_src")"
            else
                me_log "$me_bin" --dump-"$me_dump" --sci-dir="$me_sci" "$@" \
                    "$(basename "$me_src")"
                # shellcheck disable=SC2086
                "$me_bin" --dump-"$me_dump" --sci-dir="$me_sci" "$@" \
                    "$(basename "$me_src")"
            fi
        ) > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        return 0
    fi

    case $me_mode in
    parse)
        me_log "$me_safec" --json --parse-only --sci-dir="$me_sci" "$@" "$me_src"
        "$me_safec" --json --parse-only --sci-dir="$me_sci" "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    check|typeck|borrowck)
        # `typeck` is M2's `check` without --stop-after, i.e. it runs the
        # whole pipeline including M3's type checker.  `borrowck` (M5) is
        # the same `safec --check` invocation, run through every Stage row
        # so M5's `borrowck` row (after M4's `generics`) executes.  Keeping
        # separate mode names lets a test say which stage it is about.
        me_log "$me_safec" --json check --sci-dir="$me_sci" "$@" "$me_src"
        "$me_safec" --json check --sci-dir="$me_sci" "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    compile)
        # `safec compile FILE -o OUT` does not write C: cmd_compile.c's
        # contract is "write FILE.sci for the processed unit".  C emission is
        # build's job, so the mode asks build for the C only (--emit-only
        # --emit-c, into this test's temp dir) and compiles what it wrote.
        # Calling `compile -o` here was why this mode never reached $CC: the
        # C file did not exist, and $CC failed on a missing input while the
        # safec side looked clean.
        me_cdir=$me_tmp/c
        me_paths=$me_tmp/c.paths
        me_log "$me_safec" --json build --sci-dir="$me_sci" "$@" "$me_src" \
            --emit-only --emit-c --build-dir "$me_cdir"
        "$me_safec" --json build --sci-dir="$me_sci" "$@" "$me_src" \
            --emit-only --emit-c --build-dir "$me_cdir" \
            > "$me_tmp/c.raw" 2> "$me_tmp/c.err"
        me_rc=$?
        # build prints each generated C path on stdout; c.out keeps only the
        # NDJSON diagnostic records the checker side is judged from, so an ok_
        # test is not failed by a path line and a golden dump is unaffected.
        grep '^{' "$me_tmp/c.raw" > "$me_tmp/c.out"
        grep '/.*\.c$' "$me_tmp/c.raw" > "$me_paths"
        rm -f "$me_tmp/c.raw"
        if [ "$me_rc" -eq 0 ] && [ ! -s "$me_paths" ]; then
            # Upstream promise broken: a clean build that emitted no C.  Fail
            # loudly here instead of handing $CC a file that is not there.
            printf 'mode_exec: build emitted no C for %s\n' "$me_src" \
                >> "$me_tmp/c.err"
            me_rc=1
        fi
        printf '%d\n' "$me_rc" > "$me_tmp/c.rc"
        if [ "$me_rc" -eq 0 ]; then
            # The generated C must compile; its stderr is appended to c.err.
            # -std=c11 matches what `build` uses: the emitted C spells
            # _Alignof and repeats a typedef, both of which -std=c99
            # -pedantic rejects.  -Wno-unknown-pragmas covers the file's
            # leading `#pragma STDC FP_CONTRACT ON`; -I is the runtime
            # directory (safec_trap.h, safec_str.h) plus the build dir for a
            # multi-unit build's shared header.
            # SAFEC_REPO means the repository root to the make targets and
            # the compiler root to one.sh's own default, so every candidate
            # is tried in turn; the one holding safec_trap.h wins.  Each
            # candidate is tested in place (not through a word-split list) so
            # a repository path with a space still reaches $CC intact.
            if [ -n "${SAFEC_HOME:-}" ] &&
                [ -f "$SAFEC_HOME/runtime/safec_trap.h" ]; then
                me_inc=$SAFEC_HOME/runtime
            elif [ -n "${SAFEC_REPO:-}" ] &&
                [ -f "$SAFEC_REPO/compiler/runtime/safec_trap.h" ]; then
                me_inc=$SAFEC_REPO/compiler/runtime
            elif [ -n "${SAFEC_REPO:-}" ] &&
                [ -f "$SAFEC_REPO/runtime/safec_trap.h" ]; then
                me_inc=$SAFEC_REPO/runtime
            elif [ -f "$(dirname "$me_safec")/../runtime/safec_trap.h" ]; then
                me_inc=$(dirname "$me_safec")/../runtime
            else
                me_inc=runtime
            fi
            me_n=0
            while IFS= read -r me_c; do
                [ -n "$me_c" ] || continue
                me_n=$((me_n + 1))
                me_log "$me_cc" -std=c11 -Wall -Wextra -pedantic \
                    -Wno-unknown-pragmas -Werror $me_cflags \
                    -I "$me_inc" -I "$me_cdir" -c "$me_c" -o "$me_tmp/out$me_n.o"
                # shellcheck disable=SC2086
                "$me_cc" -std=c11 -Wall -Wextra -pedantic \
                    -Wno-unknown-pragmas -Werror $me_cflags \
                    -I "$me_inc" -I "$me_cdir" \
                    -c "$me_c" -o "$me_tmp/out$me_n.o" 2>> "$me_tmp/c.err"
                me_crc=$?
                if [ "$me_crc" -ne 0 ]; then
                    printf '%d\n' "$me_crc" > "$me_tmp/c.rc"
                    break
                fi
            done < "$me_paths"
        fi
        ;;
    run)
        # The generated C and objects go to this test's own build directory:
        # run.sh backgrounds every test, so the default "build" in the
        # repository root is shared and two tests whose units share a
        # basename (main.sc, dep.sc) overwrite each other's C between
        # emission and compilation.
        me_log "$me_safec" --json build --sci-dir="$me_sci" "$@" "$me_src" \
            --build-dir "$me_tmp/build" -o "$me_tmp/prog"
        "$me_safec" --json build --sci-dir="$me_sci" "$@" "$me_src" \
            --build-dir "$me_tmp/build" \
            -o "$me_tmp/prog" > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        me_rc=$?
        printf '%d\n' "$me_rc" > "$me_tmp/c.rc"
        if [ -f "$me_hdr" ]; then
            awk -F'\t' '$1=="stdin"{print substr($0,index($0,"\t")+1)}' \
                "$me_hdr" > "$me_tmp/p.stdin"
        else
            : > "$me_tmp/p.stdin"
        fi
        if [ "$me_rc" -eq 0 ] && [ -x "$me_tmp/prog" ]; then
            (cd "$me_tmp" && ./prog $me_args <p.stdin >p.out 2>p.err)
            printf '%d\n' "$?" > "$me_tmp/p.rc"
        else
            : > "$me_tmp/p.out"
            printf 'mode_exec: program not run (build rc=%d)\n' "$me_rc" \
                > "$me_tmp/p.err"
            printf '127\n' > "$me_tmp/p.rc"
        fi
        ;;
    proof)
        me_log "$me_safec" --json check --sci-dir="$me_sci" "$@" "$me_src"
        "$me_safec" --json check --sci-dir="$me_sci" "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    judge)
        me_judge=$(dirname "$me_safec")/judge
        me_log "$me_judge" "$@" "$me_src"
        "$me_judge" "$@" "$me_src" > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    esac
    return 0
}
