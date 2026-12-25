# mode.sh -- craft command lines per test mode (testing.md 9 and 11).
#
# Sourced by tests/lib/one.sh; POSIX sh only (no arrays, local, [[ ]]).
# set -u safe: every variable read has a default.
#
#   mode_exec MODE SRC TMP [FLAGS...]
#
# MODE is one of parse, check, typeck, borrowck, compile, run (anything
# else: message on stderr, return 2). SRC is the test source file. FLAGS
# are extra craft flags from the // flags: directive, already word-split
# by the caller.
#
# Writes in TMP:
#   c.out   stdout of the craft run (NDJSON, or dump text for // dump:)
#   c.err   stderr of the craft run
#   c.rc    exit status of the craft run (compile mode: made non-zero if
#           the generated C fails the C-compiler check)
#   run also writes p.out, p.err, p.rc (program stdout/stderr/status)
#           and p.stdin (the program's input lines).
#   cmd     the exact craft (and C compiler) command lines, for -v output
#   sci/    the test's private interface directory (--sci-dir)
#
# The parsed test header is read from TMP/hdr (KEY<TAB>VALUE lines).
# Keys used: dump (kind), args (program arguments, word-split),
#            stdin (repeatable; each value is one input line, an empty
#            value is one empty line).
# The craft binary is ${CRAFT:-build/craft}; a relative path that is not
# executable from the current directory is retried as
# $(dirname "$0")/../../$CRAFT before being reported as missing.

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
    me_craft=${CRAFT:-build/craft}
    me_cc=${CC:-cc}
    me_cflags=${CRAFT_CFLAGS:-}
    # Every test writes its interfaces into its own directory.  By default
    # craft writes an imported unit's `.crafti` beside that unit's source, so
    # parallel tests share `compiler/std/meta.craft`, `compiler/std/target.craft`
    # and `tests/lib/std/str.craft` through one truncating fopen: one test
    # rebuilding while another reads corrupts the reader (or swaps the
    # configuration `--ptr-bits` selects).  `--sci-dir` keeps each test's
    # writes private.  The mirror is deep enough that the `../../std/...`
    # includes used by the fixtures stay inside the test's temp directory.
    me_sci=$me_tmp/sci/p/r/i/v/a/t/e
    mkdir -p "$me_sci" || return 2
    # An interface a fixture ships beside its source (tests/sci/
    # err_malformed/dep.crafti) must still be visible to the compiler.
    me_tdir=$(dirname "$me_src")
    for me_f in "$me_tdir"/*.crafti; do
        [ -f "$me_f" ] || continue
        cp "$me_f" "$me_sci/$(basename "$me_f")" || return 2
    done
    : > "$me_tmp/cmd"
    # Directory tests are passed to craft as -I so units may use each other.
    # The option and its directory are prepended to "$@" as two separate
    # words rather than kept in one string: a repository path with a space in
    # it must reach craft as one argument (a split path made `craft` report
    # "cannot read ci" and the whole module area fail).
    case $me_src in
    */main.craft) set -- -I "$(dirname "$me_src")" "$@" ;;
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

    # Resolve a relative craft path that does not work from the cwd.
    case $me_craft in
    /*) ;;
    *)
        if [ ! -x "$me_craft" ] && ! command -v "$me_craft" >/dev/null 2>&1
        then
            me_alt=$(dirname "$0")/../../$me_craft
            if [ -x "$me_alt" ]; then
                me_craft=$me_alt
            fi
        fi
        ;;
    esac

    # Missing binary: record it in the test's files, do not abort.
    if [ ! -x "$me_craft" ] && ! command -v "$me_craft" >/dev/null 2>&1
    then
        : > "$me_tmp/c.out"
        printf 'mode_exec: craft not found: %s\n' "$me_craft" > "$me_tmp/c.err"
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
        me_bin=$me_craft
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
        if [ "$me_dump" = sci ]; then
            # The per-build compiler ID is intentionally not a golden value.
            sed -i '/^(build "/d' "$me_tmp/c.out"
        fi
        return 0
    fi

    case $me_mode in
    parse)
        me_log "$me_craft" --json --parse-only --sci-dir="$me_sci" "$@" "$me_src"
        "$me_craft" --json --parse-only --sci-dir="$me_sci" "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    check|typeck|borrowck)
        # `typeck` is M2's `check` without --stop-after, i.e. it runs the
        # whole pipeline including M3's type checker.  `borrowck` (M5) is
        # the same `craft --check` invocation, run through every Stage row
        # so M5's `borrowck` row (after M4's `generics`) executes.  Keeping
        # separate mode names lets a test say which stage it is about.
        me_log "$me_craft" --json check --sci-dir="$me_sci" "$@" "$me_src"
        "$me_craft" --json check --sci-dir="$me_sci" "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    compile)
        # The compile mode drives `craft compile`: c43 makes the M6 unit
        # pipeline write FILE.c into --out-dir and, with --strict-c, run the
        # configured C compiler over the generated C with the strict flag
        # set.  CRAFT_CFLAGS is read from the environment by the driver, so
        # sanitizer flags reach the C compiler unchanged.
        me_cdir=$me_tmp/c
        me_log "$me_craft" --json compile --sci-dir="$me_sci" \
            --out-dir "$me_cdir" --strict-c "$@" "$me_src"
        "$me_craft" --json compile --sci-dir="$me_sci" \
            --out-dir "$me_cdir" --strict-c "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    run)
        # Build into this test's own directory: run.sh backgrounds every test,
        # so the default output directory in the repository root is shared.
        # --out-dir names the generated-C/object directory, -o the binary, and
        # --strict-c checks the C output strictly; CRAFT_CFLAGS is read by the
        # driver's C compiler invocation (cc_options).
        me_log "$me_craft" --json build --sci-dir="$me_sci" \
            --out-dir "$me_tmp/build" -o "$me_tmp/prog" --strict-c \
            "$@" "$me_src"
        "$me_craft" --json build --sci-dir="$me_sci" \
            --out-dir "$me_tmp/build" -o "$me_tmp/prog" --strict-c \
            "$@" "$me_src" > "$me_tmp/c.out" 2> "$me_tmp/c.err"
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
        me_log "$me_craft" --json check --sci-dir="$me_sci" "$@" "$me_src"
        "$me_craft" --json check --sci-dir="$me_sci" "$@" "$me_src" \
            > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    judge)
        me_judge=$(dirname "$me_craft")/judge
        me_log "$me_judge" "$@" "$me_src"
        "$me_judge" "$@" "$me_src" > "$me_tmp/c.out" 2> "$me_tmp/c.err"
        printf '%d\n' "$?" > "$me_tmp/c.rc"
        ;;
    esac
    return 0
}
