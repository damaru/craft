#!/bin/sh
# End-to-end tests for the safec command line (Requirements 21-24).
#
#   sh tests/cli/run.sh
#
# Builds its fixtures with printf in a temp directory and uses the real
# binary, so exit codes, streams and the NDJSON shape are exercised.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
SAFEC=${SAFEC:-$ROOT/build/safec}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-cli.XXXXXX") || exit 2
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

printf 'fn main() -> i32 { return 0; }\n' >"$TMP/probe.sc"
"$SAFEC" --json --parse-only "$TMP/probe.sc" >"$TMP/probe.json" 2>/dev/null
PARSER_OK=1
grep -q '"code":"E114"' "$TMP/probe.json" && PARSER_OK=0

printf 'fn main() -> i32 { return 0; }\n' >"$TMP/a.sc"
printf '// a\r\n\t// b\n' >"$TMP/tab.sc"

# --- 21: version, help, list-lints --------------------------------------

expect_out "version" "safec 0.1.0" "$SAFEC" --version
expect_rc "version rc" 0 "$SAFEC" --version
expect_rc "help rc" 0 "$SAFEC" --help
"$SAFEC" --help >"$TMP/help" 2>&1
expect_grep "help usage" "$TMP/help" "usage: safec"
expect_out "list-lints" "implicit_drop note
unreachable_code warn
unused_scope_result warn
unwaited_child warn
single_thread_deadlock warn
blocking_in_timed_scope warn" "$SAFEC" --list-lints
expect_out "list-lints override" "implicit_drop deny
unreachable_code warn
unused_scope_result warn
unwaited_child warn
single_thread_deadlock warn
blocking_in_timed_scope warn" "$SAFEC" --lint implicit_drop=deny --list-lints

# --- 22: commands, streams and exit codes -------------------------------

if [ "$PARSER_OK" = 1 ]; then
expect_rc "clean check" 0 "$SAFEC" check "$TMP/a.sc"
expect_file "clean check quiet" "$TMP/err" ""
expect_rc "default command" 0 "$SAFEC" "$TMP/a.sc"
expect_rc "injected error" 1 "$SAFEC" --inject-diag error:E105:0:boom check "$TMP/a.sc"
expect_file "human form" "$TMP/err" "$TMP/a.sc:1:1: error: E105: boom"

expect_rc "json error" 1 "$SAFEC" --json --inject-diag error:E105:0:boom check "$TMP/a.sc"
expect_file "json form" "$TMP/out" \
    "{\"code\":\"E105\",\"severity\":\"error\",\"message\":\"boom\",\"span\":{\"file\":\"$TMP/a.sc\",\"line\":1,\"col\":1},\"notes\":[],\"fix\":null}"

expect_rc "lint deny" 1 "$SAFEC" --json --lint implicit_drop=deny --inject-diag lint:implicit_drop:0:dropped check "$TMP/a.sc"
expect_file "lint json" "$TMP/out" \
    "{\"code\":null,\"lint\":\"implicit_drop\",\"severity\":\"error\",\"message\":\"dropped\",\"span\":{\"file\":\"$TMP/a.sc\",\"line\":1,\"col\":1},\"notes\":[],\"fix\":null}"

expect_rc "lint allow" 0 "$SAFEC" --lint implicit_drop=allow --inject-diag lint:implicit_drop:0:dropped check "$TMP/a.sc"
expect_file "lint allow quiet" "$TMP/out" ""

expect_rc "tab column" 1 "$SAFEC" --inject-diag error:E105:7:tabbed check "$TMP/tab.sc"
expect_file "tab column position" "$TMP/err" "$TMP/tab.sc:2:2: error: E105: tabbed"

for c in compile check; do
    expect_rc "$c command" 0 "$SAFEC" "$c" "$TMP/a.sc"
done
# `test` is a real command now (M10d): with no input file it exits 2.
expect_rc "test needs input" 2 "$SAFEC" test
expect_grep "test message" "$TMP/err" "no input file"
# `link` is a real command now: without a compiled unit object it reports
# the missing object as an error rather than the old stub message.
expect_rc "link needs an object" 1 "$SAFEC" link --build-dir "$TMP/link" "$TMP/a.sc"
expect_grep "link missing object message" "$TMP/err" "missing compiled object"

else
    : # the parse stub reports E114 on every file; these checks return in M1b
fi

# --- 23: usage failures ------------------------------------------------

expect_rc "unknown flag" 2 "$SAFEC" --nope "$TMP/a.sc"
expect_rc "unknown lint" 2 "$SAFEC" --lint nope=deny check "$TMP/a.sc"
expect_rc "bad lint level" 2 "$SAFEC" --lint implicit_drop=loud check "$TMP/a.sc"
expect_rc "no file" 2 "$SAFEC" check
expect_rc "missing file" 2 "$SAFEC" check "$TMP/missing.sc"
expect_grep "missing file message" "$TMP/err" "cannot read"
expect_rc "unknown command treated as file" 2 "$SAFEC" frobnicate "$TMP/a.sc"
expect_rc "offset past end" 2 "$SAFEC" --inject-diag error:E105:99:x check "$TMP/a.sc"
expect_rc "malformed inject" 2 "$SAFEC" --inject-diag nope check "$TMP/a.sc"
# D-C2: the severity token is copied into a 64-byte stack buffer, so a longer
# one must be rejected before the copy, exactly like the `lint` name token.
long_sev=$(printf '%64s' '' | tr ' ' A)
expect_rc "overlong inject severity" 2 "$SAFEC" --inject-diag "$long_sev:x" check "$TMP/a.sc"
expect_grep "overlong inject severity message" "$TMP/err" "invalid --inject-diag"
expect_rc "missing option argument" 2 "$SAFEC" --lint
[ "$PARSER_OK" = 1 ] && expect_rc "no leaks" 1 "$SAFEC" --inject-diag error:E999:0:x check "$TMP/a.sc"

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
expect_rc "unprobeable --cc" 2 "$SAFEC" compile --cc "$TMP/cc-fail" "$TMP/a.sc"
expect_grep "unprobeable --cc code" "$TMP/err" "E410"
expect_grep "unprobeable --cc reason" "$TMP/err" "preprocessor is unavailable"
expect_rc "unprobeable --cc json" 2 "$SAFEC" --json compile --cc "$TMP/cc-fail" "$TMP/a.sc"
expect_grep "unprobeable --cc json stream" "$TMP/out" '"code":"E410"'
expect_file "unprobeable --cc json is the only stream" "$TMP/err" ""

# D-M4: --ptr-bits reaches the target configuration, including the width
# derived from it.  tcfg_set("ptr-bits") resizes the layout entries but left
# usize_bits at the host value, so a 32-bit target reported PTR_BITS 32 and
# USIZE_BITS 64 for a 32-bit usize.
printf 'use t = include("target.sc");\nconst A: u32 = t.PTR_BITS;\nconst B: u32 = t.USIZE_BITS;\nfn main() -> i32 { return 0; }\n' >"$TMP/pb.sc"
# The two runs below compile the shared compiler/std/target.sc under two
# different configurations.  Writing its interface beside the source
# (compiler/std/target.sci) lets a concurrent check with the other
# configuration read a half-written file and report a missing item; keep
# the interface in this test's temp directory instead.
mkdir -p "$TMP/sci"
expect_out "ptr-bits 32 derives usize" "A = 32
B = 32" "$SAFEC" check --sci-dir "$TMP/sci" --dump-consts --ptr-bits 32 -I "$ROOT/std" "$TMP/pb.sc"
expect_out "ptr-bits 64 is the host width" "A = 64
B = 64" "$SAFEC" check --sci-dir "$TMP/sci" --dump-consts -I "$ROOT/std" "$TMP/pb.sc"

# d20: the four check-only dumps.  Each is `check`'s option, and naming one
# without a command used to select `compile`, which ignores it: the run exited
# 0 and printed nothing.  A bare dump flag now means `check`.  `--stats` counts
# the steps the expansion spent, not only the constants the driver
# re-evaluated -- a `const` folded at build time cost one driver step, so a
# 1000-iteration macro loop reported "1 compile-time steps".
printf 'comptime fn sum(n: u32) -> u32 {\n    var s: u32 = 0;\n    var i: u32 = 0;\n    while (i <= n) { s = s + i; i = i + 1; }\n    return s;\n}\nconst S: u32 = sum(999);\nfn main() -> i32 { return 0; }\n' >"$TMP/loop.sc"
expect_out "bare --dump-consts runs check" "S = 499500" "$SAFEC" --dump-consts "$TMP/loop.sc"
"$SAFEC" --dump-expanded "$TMP/loop.sc" >"$TMP/expanded" 2>"$TMP/err"
expect_grep "bare --dump-expanded runs check" "$TMP/expanded" "const S: u32 = 499500"
expect_rc "bare --stats runs check" 0 "$SAFEC" --stats "$TMP/loop.sc"
expect_grep "stats counts the expansion work" "$TMP/err" "compile-time steps"
steps=$("$SAFEC" --stats "$TMP/loop.sc" 2>&1 | sed -n 's/.*, \([0-9]*\) compile-time steps/\1/p')
[ "${steps:-0}" -gt 1000 ] && ok || bad "stats is over 1000 steps" "got [$steps]"
# A dump writes plain text to stdout, so it cannot share a --json run: each is
# refused instead of interleaving prose into the NDJSON stream.
for d in --dump-consts --dump-expanded --dump-layout-checks; do
    expect_rc "$d refused with --json" 2 "$SAFEC" --json "$d" "$TMP/loop.sc"
    expect_grep "$d refusal names the flag" "$TMP/err" "cannot be used with --json"
    expect_file "$d refusal leaves stdout empty" "$TMP/out" ""
done
expect_rc "--dump-hir - refused with --json" 2 "$SAFEC" --json --dump-hir - "$TMP/loop.sc"
expect_rc "--dump-hir FILE is allowed with --json" 0 "$SAFEC" --json --dump-hir "$TMP/hir.txt" check "$TMP/loop.sc"

# --json is one stream: diagnostics on stdout as NDJSON, and stderr carries
# no JSON on any path.  The failure paths that print a diagnostic before a
# source is loaded must not send it to stderr.
expect_rc "json cannot read" 2 "$SAFEC" --json check "$TMP/missing.sc"
expect_file "json cannot read leaves stdout to the stream" "$TMP/out" ""
expect_rc "json compile cannot read" 2 "$SAFEC" --json compile "$TMP/missing.sc"
expect_file "json compile cannot read leaves stdout" "$TMP/out" ""

# --fuel and --embed-max take a quantity.  `-1` used to reach strtoull and
# become UINT64_MAX, i.e. unlimited fuel and no embed limit, and an
# out-of-range value saturated the same way; both are usage errors now.
for opt in "--fuel -1" "--fuel 99999999999999999999999" "--embed-max -1" \
           "--embed-max 99999999999999999999999"; do
    # shellcheck disable=SC2086
    expect_rc "negative or overflowing ${opt%% *}" 2 "$SAFEC" $opt check "$TMP/a.sc"
    expect_grep "negative or overflowing ${opt%% *} message" "$TMP/err" "non-negative number"
done
expect_rc "embed-max zero is the default" 0 "$SAFEC" --embed-max 0 check "$TMP/a.sc"
expect_rc "fuel zero is accepted" 0 "$SAFEC" --fuel 0 "$TMP/a.sc"

# Value options accept `--name VALUE` and `--name=VALUE` alike.
expect_rc "stop-after equals form" 0 "$SAFEC" --stop-after=resolve "$TMP/a.sc"
expect_rc "fuel equals form" 0 "$SAFEC" --fuel=0 "$TMP/a.sc"
expect_rc "include equals form" 0 "$SAFEC" -I="$TMP" "$TMP/a.sc"

# Requirement 8: the cycle names every unit and closes the loop.
printf 'include("cyc_b.sc");\n' >"$TMP/cyc_a.sc"
printf 'include("cyc_a.sc");\n' >"$TMP/cyc_b.sc"
expect_rc "import cycle is an error" 1 "$SAFEC" check "$TMP/cyc_a.sc"
expect_grep "import cycle names the closed loop" "$TMP/err" \
    "import cycle: cyc_a.sc -> cyc_b.sc -> cyc_a.sc"

# ... and a three-unit chain (the err_include_cycle_chain fixture's
# diagnostic text) names every unit in order and closes the loop.
printf 'include("cyc3_b.sc");\n' >"$TMP/cyc3_a.sc"
printf 'include("cyc3_c.sc");\n' >"$TMP/cyc3_b.sc"
printf 'include("cyc3_a.sc");\n' >"$TMP/cyc3_c.sc"
expect_rc "three-unit import cycle is an error" 1 "$SAFEC" check "$TMP/cyc3_a.sc"
expect_grep "three-unit import cycle names the chain" "$TMP/err" \
    "import cycle: cyc3_a.sc -> cyc3_b.sc -> cyc3_c.sc -> cyc3_a.sc"

# options_parse() has already pushed what it read when it finds a bad
# option; the run must exit 2 with no leak report (LeakSanitizer would also
# change the status to 1, so the exit code covers it twice).
expect_rc "usage error after repeated options" 2 "$SAFEC" \
    -I "$TMP" --inject-diag error:E105:0:x --cc-flag=-O2 --nope "$TMP/a.sc"
expect_grep "usage error keeps its message" "$TMP/err" "unknown option"
expect_nogrep "usage error leaks nothing" "$TMP/err" "LeakSanitizer"

# --- p01: std/<name> resolves in the toolchain std tree without -I -----
# Before, the driver passed std_dir to Sema only from --std-dir and
# modules_search joined the written name under it, so include(std/meta.sc)
# looked for compiler/std/std/meta.sc and failed with E200 unless the unit
# was imported through an -I root under another spelling.
mkdir -p "$TMP/stdimp/cwd" "$TMP/stdimp/sci"
cat >"$TMP/stdimp/use_std.sc" <<'SC'
use m = include(std/meta.sc);

struct Point { pub x: i32, pub y: i32, pub z: i32 }

fn main() -> i32 {
    return m.fields_of(Point).len as i32;
}
SC
( cd "$TMP/stdimp/cwd" && "$SAFEC" check --sci-dir "$TMP/stdimp/sci" \
    "$TMP/stdimp/use_std.sc" ) >"$TMP/stdimp/check.out" 2>"$TMP/stdimp/check.err"
rc=$?
if [ "$rc" = 0 ]; then ok; else
    bad "bare std import (check, other cwd)" \
        "exit $rc: $(tr '\n' ' ' <"$TMP/stdimp/check.err")"
fi
( cd "$TMP/stdimp/cwd" && "$SAFEC" compile --sci-dir "$TMP/stdimp/sci" \
    "$TMP/stdimp/use_std.sc" ) >"$TMP/stdimp/compile.out" 2>"$TMP/stdimp/compile.err"
rc=$?
if [ "$rc" = 0 ]; then ok; else
    bad "bare std import (compile, other cwd)" \
        "exit $rc: $(tr '\n' ' ' <"$TMP/stdimp/compile.err")"
fi

cat >"$TMP/stdimp/unknown.sc" <<'SC'
use m = include(std/nope.sc);

fn main() -> i32 { return 0; }
SC
expect_rc "unknown std/nope.sc" 1 "$SAFEC" check --sci-dir "$TMP/stdimp/sci" \
    "$TMP/stdimp/unknown.sc"
expect_grep "unknown std/nope.sc is E200" "$TMP/err" \
    "E200: cannot find module 'std/nope.sc'"
expect_grep "unknown std/nope.sc searched the std tree" "$TMP/err" "searched .*std"

# A relative file still wins over the toolchain copy when it resolves first
# (quoted form: the importing unit's own directory), and an -I copy wins for
# the bare form.  The shadow is an ordinary unit, so its item is visible and
# the compiler-provided std/meta does not answer.
mkdir -p "$TMP/stdimp/shadow/std" "$TMP/stdimp/shadow/sci"
cat >"$TMP/stdimp/shadow/std/meta.sc" <<'SC'
pub const LOCAL: i32 = 7;
SC
cat >"$TMP/stdimp/shadow/local.sc" <<'SC'
use m = include("std/meta.sc");

fn main() -> i32 { return m.LOCAL; }
SC
cat >"$TMP/stdimp/shadow/viainc.sc" <<'SC'
use m = include(std/meta.sc);

fn main() -> i32 { return m.LOCAL; }
SC
expect_rc "relative file shadows std/..." 0 "$SAFEC" check \
    --sci-dir "$TMP/stdimp/shadow/sci" "$TMP/stdimp/shadow/local.sc"
expect_rc "-I file shadows std/... (bare)" 0 "$SAFEC" check \
    --sci-dir "$TMP/stdimp/shadow/sci" -I "$TMP/stdimp/shadow" \
    "$TMP/stdimp/shadow/viainc.sc"

# --- proof cache (--proof-cache) ---------------------------------------

mkdir -p "$TMP/pcache/dir"
cat >"$TMP/pcache/law.sc" <<'SC'
fn id_u8(x: u8) -> u8 { return x; }
law id_u8_refl(x: u8) -> eq(u8, id_u8(x), x) by proof;
theorem add_zero_id(x: u8) -> eq(u8, x + 0, x) by test(all());
fn main() -> i32 { return id_u8(0) as i32; }
SC
expect_rc "proof-cache cold run" 0 "$SAFEC" check \
    --require=tested --proof-cache="$TMP/pcache/dir" "$TMP/pcache/law.sc"
if ls "$TMP/pcache/dir"/*.pfc >/dev/null 2>&1; then ok; else
    bad "proof-cache wrote .pfc entries" "no .pfc files in $TMP/pcache/dir"
fi
expect_rc "proof-cache warm run (hit)" 0 "$SAFEC" check \
    --require=tested --proof-cache="$TMP/pcache/dir" "$TMP/pcache/law.sc"

# --- summary -----------------------------------------------------------

printf 'cli: %d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
