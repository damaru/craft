#!/bin/sh
# End-to-end tests for the craft command line (Requirements 21-24).
#
#   sh tests/cli/run.sh
#
# Builds its fixtures with printf in a temp directory and uses the real
# binary, so exit codes, streams and the NDJSON shape are exercised.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-cli.XXXXXX") || exit 2
if [ -z "${CRAFT_CACHE_DIR:-}" ]; then
    CRAFT_CACHE_DIR="$TMP/cache"
    mkdir -p "$CRAFT_CACHE_DIR"
    export CRAFT_CACHE_DIR
fi
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

pass=0
fail=0

ok() { pass=$((pass + 1)); }

bad() {
    fail=$((fail + 1))
    printf 'FAIL %s: %s\n' "$1" "$2"
}

expect_rc() { # expect_rc DESC WANT CMD...
    d=$1; want=$2
    shift 2
    "$@" >"$TMP/out" 2>"$TMP/err"
    got=$?
    [ "$got" = "$want" ] && ok || bad "$d" "exit $got, wanted $want"
}

expect_out() { # expect_out DESC WANT CMD...
    d=$1; want=$2
    shift 2
    got=$("$@" 2>/dev/null)
    [ "$got" = "$want" ] && ok || bad "$d" "stdout [$got], wanted [$want]"
}

expect_file() { # expect_file DESC FILE WANT
    got=$(cat "$2")
    [ "$got" = "$3" ] && ok || bad "$1" "file [$got], wanted [$3]"
}

expect_grep() { # expect_grep DESC FILE PATTERN
    grep -q -- "$3" "$2" && ok || bad "$1" "no match for [$3]"
}

expect_nogrep() { # expect_nogrep DESC FILE PATTERN
    grep -q -- "$3" "$2" && bad "$1" "unexpected [$3]" || ok
}

printf 'fn main() -> i32 { return 0; }\n' >"$TMP/probe.craft"
"$CRAFT" --json --parse-only "$TMP/probe.craft" >"$TMP/probe.json" 2>/dev/null
PARSER_OK=1
grep -q '"code":"E114"' "$TMP/probe.json" && PARSER_OK=0

printf 'fn main() -> i32 { return 0; }\n' >"$TMP/a.craft"
printf '// a\r\n\t// b\n' >"$TMP/tab.craft"

# --- 21: version, help, list-lints --------------------------------------

"$CRAFT" --version >"$TMP/version" 2>/dev/null
case $(cat "$TMP/version") in
    "craft 0.1.0+"*) ok ;;
    *) bad "version" "got [$(cat "$TMP/version")], wanted build ID prefix" ;;
esac
expect_rc "version rc" 0 "$CRAFT" --version
expect_rc "help rc" 0 "$CRAFT" --help
"$CRAFT" --help >"$TMP/help" 2>&1
expect_grep "help usage" "$TMP/help" "usage: craft"
expect_out "list-lints" "implicit_drop note
unreachable_code warn
unused_scope_result warn
unwaited_child warn
single_thread_deadlock warn
blocking_in_timed_scope warn" "$CRAFT" --list-lints
expect_out "list-lints override" "implicit_drop deny
unreachable_code warn
unused_scope_result warn
unwaited_child warn
single_thread_deadlock warn
blocking_in_timed_scope warn" "$CRAFT" --lint implicit_drop=deny --list-lints

# --- 22: commands, streams and exit codes -------------------------------

if [ "$PARSER_OK" = 1 ]; then
expect_rc "clean check" 0 "$CRAFT" check "$TMP/a.craft"
expect_file "clean check quiet" "$TMP/err" ""
expect_rc "default command" 0 "$CRAFT" "$TMP/a.craft"
expect_rc "injected error" 1 "$CRAFT" --inject-diag error:E105:0:boom check "$TMP/a.craft"
expect_file "human form" "$TMP/err" "$TMP/a.craft:1:1: error: E105: boom"

expect_rc "json error" 1 "$CRAFT" --json --inject-diag error:E105:0:boom check "$TMP/a.craft"
expect_file "json form" "$TMP/out" \
    "{\"code\":\"E105\",\"severity\":\"error\",\"message\":\"boom\",\"span\":{\"file\":\"$TMP/a.craft\",\"line\":1,\"col\":1},\"notes\":[],\"fix\":null}"

expect_rc "lint deny" 1 "$CRAFT" --json --lint implicit_drop=deny --inject-diag lint:implicit_drop:0:dropped check "$TMP/a.craft"
expect_file "lint json" "$TMP/out" \
    "{\"code\":null,\"lint\":\"implicit_drop\",\"severity\":\"error\",\"message\":\"dropped\",\"span\":{\"file\":\"$TMP/a.craft\",\"line\":1,\"col\":1},\"notes\":[],\"fix\":null}"

expect_rc "lint allow" 0 "$CRAFT" --lint implicit_drop=allow --inject-diag lint:implicit_drop:0:dropped check "$TMP/a.craft"
expect_file "lint allow quiet" "$TMP/out" ""

expect_rc "tab column" 1 "$CRAFT" --inject-diag error:E105:7:tabbed check "$TMP/tab.craft"
expect_file "tab column position" "$TMP/err" "$TMP/tab.craft:2:2: error: E105: tabbed"

for c in compile check; do
    expect_rc "$c command" 0 "$CRAFT" "$c" "$TMP/a.craft"
done
# `test` is a real command now (M10d): with no input file it exits 2.
expect_rc "test needs input" 2 "$CRAFT" test
expect_grep "test message" "$TMP/err" "no input file"
# `link` is a real command now: without a compiled unit object it reports
# the missing object as an error rather than the old stub message.
expect_rc "link needs an object" 1 "$CRAFT" link --build-dir "$TMP/link" "$TMP/a.craft"
expect_grep "link missing object message" "$TMP/err" "missing compiled object"

else
    : # the parse stub reports E114 on every file; these checks return in M1b
fi

# --- 23: usage failures ------------------------------------------------

expect_rc "unknown flag" 2 "$CRAFT" --nope "$TMP/a.craft"
expect_rc "unknown lint" 2 "$CRAFT" --lint nope=deny check "$TMP/a.craft"
expect_rc "bad lint level" 2 "$CRAFT" --lint implicit_drop=loud check "$TMP/a.craft"
expect_rc "no file" 2 "$CRAFT" check
expect_rc "missing file" 2 "$CRAFT" check "$TMP/missing.craft"
expect_grep "missing file message" "$TMP/err" "cannot read"
expect_rc "unknown command treated as file" 2 "$CRAFT" frobnicate "$TMP/a.craft"
expect_rc "offset past end" 2 "$CRAFT" --inject-diag error:E105:99:x check "$TMP/a.craft"
expect_rc "malformed inject" 2 "$CRAFT" --inject-diag nope check "$TMP/a.craft"
# D-C2: the severity token is copied into a 64-byte stack buffer, so a longer
# one must be rejected before the copy, exactly like the `lint` name token.
long_sev=$(printf '%64s' '' | tr ' ' A)
expect_rc "overlong inject severity" 2 "$CRAFT" --inject-diag "$long_sev:x" check "$TMP/a.craft"
expect_grep "overlong inject severity message" "$TMP/err" "invalid --inject-diag"
expect_rc "missing option argument" 2 "$CRAFT" --lint
[ "$PARSER_OK" = 1 ] && expect_rc "no leaks" 1 "$CRAFT" --inject-diag error:E999:0:x check "$TMP/a.craft"

# D-M1: a --cc that cannot be probed is a command-line error.  cc_probe
# records E410 (with the compiler's own reason as a note) and cmd_compile
# prints it; before, the diagnostic was dropped and the run either exited 0
# or reported an unrelated failure later.  The exit status also carries the
# leak check: a leak makes LeakSanitizer exit 1, and the probe used to leak
# path/name/version on exactly this path.
cat >"$TMP/cc-fail" <<'GREP'
#!/bin/sh
echo 'cc-fail: preprocessor is unavailable' >&2
exit 1
GREP
chmod +x "$TMP/cc-fail"
expect_rc "unprobeable --cc" 2 "$CRAFT" compile --cc "$TMP/cc-fail" "$TMP/a.craft"
expect_grep "unprobeable --cc code" "$TMP/err" "E410"
expect_grep "unprobeable --cc reason" "$TMP/err" "preprocessor is unavailable"
expect_rc "unprobeable --cc json" 2 "$CRAFT" --json compile --cc "$TMP/cc-fail" "$TMP/a.craft"
expect_grep "unprobeable --cc json stream" "$TMP/out" '"code":"E410"'
expect_file "unprobeable --cc json is the only stream" "$TMP/err" ""

# D-M4: --ptr-bits reaches the target configuration, including the width
# derived from it.  tcfg_set("ptr-bits") resizes the layout entries but left
# usize_bits at the host value, so a 32-bit target reported PTR_BITS 32 and
# USIZE_BITS 64 for a 32-bit usize.
printf 'use t = include("target.craft");\nconst A: u32 = t.PTR_BITS;\nconst B: u32 = t.USIZE_BITS;\nfn main() -> i32 { return 0; }\n' >"$TMP/pb.craft"
# The two runs below compile the shared compiler/std/target.craft under two
# different configurations.  Writing its interface beside the source
# (compiler/std/target.crafti) lets a concurrent check with the other
# configuration read a half-written file and report a missing item; keep
# the interface in this test's temp directory instead.
mkdir -p "$TMP/sci"
expect_out "ptr-bits 32 derives usize" "A = 32
B = 32" "$CRAFT" check --sci-dir "$TMP/sci" --dump-consts --ptr-bits 32 -I "$ROOT/std" "$TMP/pb.craft"
expect_out "ptr-bits 64 is the host width" "A = 64
B = 64" "$CRAFT" check --sci-dir "$TMP/sci" --dump-consts -I "$ROOT/std" "$TMP/pb.craft"

# d20: the four check-only dumps.  Each is `check`'s option, and naming one
# without a command used to select `compile`, which ignores it: the run exited
# 0 and printed nothing.  A bare dump flag now means `check`.  `--stats` counts
# the steps the expansion spent, not only the constants the driver
# re-evaluated -- a `const` folded at build time cost one driver step, so a
# 1000-iteration macro loop reported "1 compile-time steps".
printf 'comptime fn sum(n: u32) -> u32 {\n    var s: u32 = 0;\n    var i: u32 = 0;\n    while (i <= n) { s = s + i; i = i + 1; }\n    return s;\n}\nconst S: u32 = sum(999);\nfn main() -> i32 { return 0; }\n' >"$TMP/loop.craft"
expect_out "bare --dump-consts runs check" "S = 499500" "$CRAFT" --dump-consts "$TMP/loop.craft"
"$CRAFT" --dump-expanded "$TMP/loop.craft" >"$TMP/expanded" 2>"$TMP/err"
expect_grep "bare --dump-expanded runs check" "$TMP/expanded" "const S: u32 = 499500"
expect_rc "bare --stats runs check" 0 "$CRAFT" --stats "$TMP/loop.craft"
expect_grep "stats counts the expansion work" "$TMP/err" "compile-time steps"
steps=$("$CRAFT" --stats "$TMP/loop.craft" 2>&1 | sed -n 's/.*, \([0-9]*\) compile-time steps/\1/p')
[ "${steps:-0}" -gt 1000 ] && ok || bad "stats is over 1000 steps" "got [$steps]"
# A dump writes plain text to stdout, so it cannot share a --json run: each is
# refused instead of interleaving prose into the NDJSON stream.
for d in --dump-consts --dump-expanded --dump-layout-checks; do
    expect_rc "$d refused with --json" 2 "$CRAFT" --json "$d" "$TMP/loop.craft"
    expect_grep "$d refusal names the flag" "$TMP/err" "cannot be used with --json"
    expect_file "$d refusal leaves stdout empty" "$TMP/out" ""
done
expect_rc "--dump-hir - refused with --json" 2 "$CRAFT" --json --dump-hir - "$TMP/loop.craft"
expect_rc "--dump-hir FILE is allowed with --json" 0 "$CRAFT" --json --dump-hir "$TMP/hir.txt" check "$TMP/loop.craft"

# --json is one stream: diagnostics on stdout as NDJSON, and stderr carries
# no JSON on any path.  The failure paths that print a diagnostic before a
# source is loaded must not send it to stderr.
expect_rc "json cannot read" 2 "$CRAFT" --json check "$TMP/missing.craft"
expect_file "json cannot read leaves stdout to the stream" "$TMP/out" ""
expect_rc "json compile cannot read" 2 "$CRAFT" --json compile "$TMP/missing.craft"
expect_file "json compile cannot read leaves stdout" "$TMP/out" ""

# --fuel and --embed-max take a quantity.  `-1` used to reach strtoull and
# become UINT64_MAX, i.e. unlimited fuel and no embed limit, and an
# out-of-range value saturated the same way; both are usage errors now.
for opt in "--fuel -1" "--fuel 99999999999999999999999" "--embed-max -1" \
           "--embed-max 99999999999999999999999"; do
    # shellcheck disable=SC2086
    expect_rc "negative or overflowing ${opt%% *}" 2 "$CRAFT" $opt check "$TMP/a.craft"
    expect_grep "negative or overflowing ${opt%% *} message" "$TMP/err" "non-negative number"
done
expect_rc "embed-max zero is the default" 0 "$CRAFT" --embed-max 0 check "$TMP/a.craft"
expect_rc "fuel zero is accepted" 0 "$CRAFT" --fuel 0 "$TMP/a.craft"

# Value options accept `--name VALUE` and `--name=VALUE` alike.
expect_rc "stop-after equals form" 0 "$CRAFT" --stop-after=resolve "$TMP/a.craft"
expect_rc "fuel equals form" 0 "$CRAFT" --fuel=0 "$TMP/a.craft"
expect_rc "include equals form" 0 "$CRAFT" -I="$TMP" "$TMP/a.craft"

# Requirement 8: the cycle names every unit and closes the loop.
printf 'include("cyc_b.craft");\n' >"$TMP/cyc_a.craft"
printf 'include("cyc_a.craft");\n' >"$TMP/cyc_b.craft"
expect_rc "import cycle is an error" 1 "$CRAFT" check "$TMP/cyc_a.craft"
expect_grep "import cycle names the closed loop" "$TMP/err" \
    "import cycle: cyc_a.craft -> cyc_b.craft -> cyc_a.craft"

# ... and a three-unit chain (the err_include_cycle_chain fixture's
# diagnostic text) names every unit in order and closes the loop.
printf 'include("cyc3_b.craft");\n' >"$TMP/cyc3_a.craft"
printf 'include("cyc3_c.craft");\n' >"$TMP/cyc3_b.craft"
printf 'include("cyc3_a.craft");\n' >"$TMP/cyc3_c.craft"
expect_rc "three-unit import cycle is an error" 1 "$CRAFT" check "$TMP/cyc3_a.craft"
expect_grep "three-unit import cycle names the chain" "$TMP/err" \
    "import cycle: cyc3_a.craft -> cyc3_b.craft -> cyc3_c.craft -> cyc3_a.craft"

# options_parse() has already pushed what it read when it finds a bad
# option; the run must exit 2 with no leak report (LeakSanitizer would also
# change the status to 1, so the exit code covers it twice).
expect_rc "usage error after repeated options" 2 "$CRAFT" \
    -I "$TMP" --inject-diag error:E105:0:x --cc-flag=-O2 --nope "$TMP/a.craft"
expect_grep "usage error keeps its message" "$TMP/err" "unknown option"
expect_nogrep "usage error leaks nothing" "$TMP/err" "LeakSanitizer"

# --- p01: std/<name> resolves in the toolchain std tree without -I -----
# Before, the driver passed std_dir to Sema only from --std-dir and
# modules_search joined the written name under it, so include(std/meta.craft)
# looked for compiler/std/std/meta.craft and failed with E200 unless the unit
# was imported through an -I root under another spelling.
mkdir -p "$TMP/stdimp/cwd" "$TMP/stdimp/sci"
cat >"$TMP/stdimp/use_std.craft" <<'SC'
use m = include(std/meta.craft);

struct Point { pub x: i32, pub y: i32, pub z: i32 }

fn main() -> i32 {
    return m.fields_of(Point).len as i32;
}
SC
( cd "$TMP/stdimp/cwd" && "$CRAFT" check --sci-dir "$TMP/stdimp/sci" \
    "$TMP/stdimp/use_std.craft" ) >"$TMP/stdimp/check.out" 2>"$TMP/stdimp/check.err"
rc=$?
if [ "$rc" = 0 ]; then ok; else
    bad "bare std import (check, other cwd)" \
        "exit $rc: $(tr '\n' ' ' <"$TMP/stdimp/check.err")"
fi
( cd "$TMP/stdimp/cwd" && "$CRAFT" compile --sci-dir "$TMP/stdimp/sci" \
    "$TMP/stdimp/use_std.craft" ) >"$TMP/stdimp/compile.out" 2>"$TMP/stdimp/compile.err"
rc=$?
if [ "$rc" = 0 ]; then ok; else
    bad "bare std import (compile, other cwd)" \
        "exit $rc: $(tr '\n' ' ' <"$TMP/stdimp/compile.err")"
fi

cat >"$TMP/stdimp/unknown.craft" <<'SC'
use m = include(std/nope.craft);

fn main() -> i32 { return 0; }
SC
expect_rc "unknown std/nope.craft" 1 "$CRAFT" check --sci-dir "$TMP/stdimp/sci" \
    "$TMP/stdimp/unknown.craft"
expect_grep "unknown std/nope.craft is E200" "$TMP/err" \
    "E200: cannot find module 'std/nope.craft'"
expect_grep "unknown std/nope.craft searched the std tree" "$TMP/err" "searched .*std"

# A relative file still wins over the toolchain copy when it resolves first
# (quoted form: the importing unit's own directory), and an -I copy wins for
# the bare form.  The shadow is an ordinary unit, so its item is visible and
# the compiler-provided std/meta does not answer.
mkdir -p "$TMP/stdimp/shadow/std" "$TMP/stdimp/shadow/sci"
cat >"$TMP/stdimp/shadow/std/meta.craft" <<'SC'
pub const LOCAL: i32 = 7;
SC
cat >"$TMP/stdimp/shadow/local.craft" <<'SC'
use m = include("std/meta.craft");

fn main() -> i32 { return m.LOCAL; }
SC
cat >"$TMP/stdimp/shadow/viainc.craft" <<'SC'
use m = include(std/meta.craft);

fn main() -> i32 { return m.LOCAL; }
SC
expect_rc "relative file shadows std/..." 0 "$CRAFT" check \
    --sci-dir "$TMP/stdimp/shadow/sci" "$TMP/stdimp/shadow/local.craft"
expect_rc "-I file shadows std/... (bare)" 0 "$CRAFT" check \
    --sci-dir "$TMP/stdimp/shadow/sci" -I "$TMP/stdimp/shadow" \
    "$TMP/stdimp/shadow/viainc.craft"

# --- proof cache (--proof-cache) ---------------------------------------

mkdir -p "$TMP/pcache/dir"
cat >"$TMP/pcache/law.craft" <<'SC'
fn id_u8(x: u8) -> u8 { return x; }
theorem id_u8_refl(x: u8) -> eq(u8, id_u8(x), x) by proof;
theorem add_zero_id(x: u8) -> eq(u8, x + 0, x) by test(all());
fn main() -> i32 { return id_u8(0) as i32; }
SC
expect_rc "proof-cache cold run" 0 "$CRAFT" check \
    --require=tested --proof-cache="$TMP/pcache/dir" "$TMP/pcache/law.craft"
if ls "$TMP/pcache/dir"/*.pfc >/dev/null 2>&1; then ok; else
    bad "proof-cache wrote .pfc entries" "no .pfc files in $TMP/pcache/dir"
fi
expect_rc "proof-cache warm run (hit)" 0 "$CRAFT" check \
    --require=tested --proof-cache="$TMP/pcache/dir" "$TMP/pcache/law.craft"

# --- summary -----------------------------------------------------------

printf 'cli: %d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
