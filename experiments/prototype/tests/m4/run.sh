#!/bin/sh
# M4 tests (compile-time interpreter, quotes, when, error, include; experiment E2).
#   E2a  foreach.sc (spec 3.5 example as a compile-time function) lowers to C99 and prints
#        what foreach_hand.sc prints; both outputs are compared.
#   E2b  when on a constant: the untaken branch holds a type error and is not checked; the
#        program compiles and runs. The same error in the taken branch is reported.
#   E2c  error() in a compile-time function reached from main: exit 1, the message, the
#        error location, and one call-path line per interpreted frame.
#   E2d  a stmt token spliced where an expr is required: exit 1, quote and call site named.
#   E2e  an infinite loop in a compile-time function: exit 1, fuel diagnostic naming the
#        function, within one second.
#   E2f  a 1000-iteration compile-time loop: --stats reports the interpreter steps.
#   E2g  include by a relative path and a computed path; -I; a cycle is an error.
#   extra: quote category checked at the quote; a type error in spliced code names the
#        quote and the call site (AC-18.4); an expr macro; error() in runtime code.

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
cd "$here" || exit 1
pass=0
fail=0
cflags="-std=c99 -Wall -Wextra -pedantic -Werror"

report_ok() {
    pass=$((pass + 1))
    echo "PASS $1"
}

report_bad() {
    fail=$((fail + 1))
    echo "FAIL $1: $2"
}

# lower_run NAME SRC: lowers SRC, compiles it as C99 together with rt.c, runs it.
# The output of the program is in $tmp/NAME.run. Prints the reason on failure.
lower_run() {
    rc=0
    "$safec" --skip-borrow --emit-c "$2" "$tmp/$1.c" >"$tmp/$1.out" 2>"$tmp/$1.err" || rc=$?
    if [ "$rc" -ne 0 ]; then
        echo "lowering exit $rc: $(cat "$tmp/$1.err")"
        return 1
    fi
    if ! cc $cflags -o "$tmp/$1.bin" "$tmp/$1.c" "$here/rt.c" 2>"$tmp/$1.cc"; then
        echo "C compile failed: $(head -5 "$tmp/$1.cc")"
        return 1
    fi
    "$tmp/$1.bin" >"$tmp/$1.run" 2>&1
    return 0
}

# expect_err NAME FILE: FILE must be rejected with exit 1 and stderr in $tmp/NAME.err.
expect_err() {
    rc=0
    "$safec" "$2" >"$tmp/$1.out" 2>"$tmp/$1.err" || rc=$?
    if [ "$rc" -ne 1 ]; then
        echo "exit $rc, want 1: $(cat "$tmp/$1.err")"
        return 1
    fi
    return 0
}

line_of() {
    grep -n -F "$2" "$1" | head -1 | cut -d: -f1
}

# ---- E2a: foreach ----------------------------------------------------------
if msg=$(lower_run e2a_foreach foreach.sc); then
    if [ "$(cat "$tmp/e2a_foreach.run")" = "$(printf '1\n2\n3')" ] &&
       grep -q 'for (int32_t i' "$tmp/e2a_foreach.c"; then
        if msg2=$(lower_run e2a_hand foreach_hand.sc); then
            if cmp -s "$tmp/e2a_foreach.run" "$tmp/e2a_hand.run"; then
                report_ok "E2a foreach: C99 output prints 1 2 3 and matches the hand-written loop"
            else
                report_bad "E2a foreach" "output differs from the hand-written loop"
            fi
        else
            report_bad "E2a hand-written" "$msg2"
        fi
    else
        report_bad "E2a foreach" "output is '$(cat "$tmp/e2a_foreach.run")'"
    fi
else
    report_bad "E2a foreach" "$msg"
fi

# ---- E2b: when on a constant ----------------------------------------------
if msg=$(lower_run e2b_when when_const.sc); then
    if [ "$(cat "$tmp/e2b_when.run")" = "$(printf '1\n1')" ]; then
        report_ok "E2b when: the untaken branch with a type error compiles; the taken branch runs"
    else
        report_bad "E2b when" "output is '$(cat "$tmp/e2b_when.run")'"
    fi
else
    report_bad "E2b when" "$msg"
fi

if expect_err e2b_sel err_when_selected.sc; then
    ln=$(line_of err_when_selected.sc "const level: i32 = true;")
    if grep -qF "err_when_selected.sc:$ln: type error: " "$tmp/e2b_sel.err"; then
        report_ok "E2b when: the taken branch is checked (error at line $ln)"
    else
        report_bad "E2b when taken" "no error at line $ln: $(cat "$tmp/e2b_sel.err")"
    fi
else
    report_bad "E2b when taken" "err_when_selected.sc was not rejected"
fi

# ---- E2c: error() with the call path ----------------------------------------
if expect_err e2c_error err_error.sc; then
    e=$(line_of err_error.sc 'error("size too large")')
    c1=$(line_of err_error.sc 'return check_size(n + 10);')
    c2=$(line_of err_error.sc 'const size: i32 = checked(1);')
    want="err_error.sc:$e: error: size too large
  in @check_size (err_error.sc:$e)
  in @checked (err_error.sc:$c1)
  from main (err_error.sc:$c2)"
    if [ "$(cat "$tmp/e2c_error.err")" = "$want" ]; then
        report_ok "E2c error(): exit 1, message, location and call path through both functions"
    else
        report_bad "E2c error()" "stderr differs: $(cat "$tmp/e2c_error.err")"
    fi
else
    report_bad "E2c error()" "$msg"
fi

# ---- E2d: splice category -----------------------------------------------------
if expect_err e2d_splice err_splice.sc; then
    q=$(line_of err_splice.sc 'return quote {')
    c=$(line_of err_splice.sc 'const v: i32 = make_stmt();')
    if grep -qF "err_splice.sc:$c: error: a stmt token from the quote at err_splice.sc:$q " \
            "$tmp/e2d_splice.err"; then
        report_ok "E2d splice: stmt token where an expr is required names quote (line $q) and call (line $c)"
    else
        report_bad "E2d splice" "stderr: $(cat "$tmp/e2d_splice.err")"
    fi
else
    report_bad "E2d splice" "$msg"
fi

# ---- E2e: fuel ------------------------------------------------------------------
if command -v timeout >/dev/null 2>&1; then
    rc=0
    timeout 1 "$safec" err_fuel.sc >"$tmp/e2e.out" 2>"$tmp/e2e.err" || rc=$?
    if [ "$rc" -eq 124 ]; then
        report_bad "E2e fuel" "did not finish within one second"
    elif [ "$rc" -eq 1 ] && grep -qF "fuel exhausted in @spin" "$tmp/e2e.err"; then
        report_ok "E2e fuel: infinite loop stopped with a diagnostic naming @spin, within 1 s"
    else
        report_bad "E2e fuel" "exit $rc: $(cat "$tmp/e2e.err")"
    fi
else
    report_bad "E2e fuel" "timeout(1) is not installed"
fi

# ---- E2f: interpreter steps ----------------------------------------------------
rc=0
"$safec" --stats --emit-c stats_loop.sc "$tmp/e2f.c" >"$tmp/e2f.out" 2>"$tmp/e2f.err" || rc=$?
steps=$(sed -n 's/.*compile-time steps: \([0-9][0-9]*\).*/\1/p' "$tmp/e2f.err")
if [ "$rc" -eq 0 ] && [ -n "$steps" ] && [ "$steps" -gt 1000 ] &&
   cc $cflags -o "$tmp/e2f.bin" "$tmp/e2f.c" "$here/rt.c" 2>/dev/null &&
   [ "$("$tmp/e2f.bin")" = "499500" ]; then
    echo "E2f steps: 1000-iteration compile-time loop = $steps interpreter steps (budget 1000000)"
    report_ok "E2f steps: loop result 499500 is compiled; step count reported"
else
    report_bad "E2f steps" "exit $rc, steps '$steps': $(cat "$tmp/e2f.err")"
fi

# ---- E2g: include ---------------------------------------------------------------
if msg=$(lower_run e2g_inc inc/main.sc); then
    if [ "$(cat "$tmp/e2g_inc.run")" = "$(printf '7\n35')" ]; then
        report_ok "E2g include: relative path and computed path are spliced; program runs"
    else
        report_bad "E2g include" "output is '$(cat "$tmp/e2g_inc.run")'"
    fi
else
    report_bad "E2g include" "$msg"
fi

rc=0
"$safec" -I inc/lib --emit-c inc/use_i/main_i.sc "$tmp/ui.c" >"$tmp/ui.out" 2>"$tmp/ui.err" || rc=$?
if [ "$rc" -eq 0 ] && cc $cflags -o "$tmp/ui.bin" "$tmp/ui.c" "$here/rt.c" 2>/dev/null &&
   [ "$("$tmp/ui.bin")" = "35" ]; then
    report_ok "E2g include: -I directory is searched after the including file's directory"
else
    report_bad "E2g -I" "exit $rc: $(cat "$tmp/ui.err")"
fi

if expect_err e2g_cycle inc/cyc/a.sc && grep -qF "include cycle: inc/cyc/a.sc -> inc/cyc/b.sc -> inc/cyc/a.sc" "$tmp/e2g_cycle.err"; then
    report_ok "E2g include: a cycle is an error that names the chain"
else
    report_bad "E2g cycle" "$(cat "$tmp/e2g_cycle.err" 2>/dev/null)"
fi

# ---- extra: quotes, splices, error in runtime code -------------------------------
if expect_err x_quote_cat err_quote_cat.sc; then
    q=$(line_of err_quote_cat.sc 'return quote {')
    if grep -qF "err_quote_cat.sc:$q: error: quote builds a stmt token, but the context requires expr" \
            "$tmp/x_quote_cat.err"; then
        report_ok "quote category: a stmt quote where an expr is required is an error at the quote"
    else
        report_bad "quote category" "$(cat "$tmp/x_quote_cat.err")"
    fi
else
    report_bad "quote category" "$msg"
fi

if expect_err x_splice_type err_splice_type.sc; then
    q=$(line_of err_splice_type.sc 'return quote { 1 + true };')
    c=$(line_of err_splice_type.sc 'const v: i32 = add_bad();')
    if grep -qF "err_splice_type.sc:$c: type error: " "$tmp/x_splice_type.err" &&
       grep -qF "spliced from the quote at err_splice_type.sc:$q)" "$tmp/x_splice_type.err"; then
        report_ok "AC-18.4: a type error in spliced code names the call site (line $c) and the quote (line $q)"
    else
        report_bad "AC-18.4 splice type error" "$(cat "$tmp/x_splice_type.err")"
    fi
else
    report_bad "AC-18.4 splice type error" "$msg"
fi

if msg=$(lower_run x_print ok_print.sc); then
    if [ "$(cat "$tmp/x_print.run")" = "$(printf '42\n7')" ]; then
        report_ok "print macro: print(a) with a runtime name and print(7) print 42 and 7"
    else
        report_bad "print macro" "output is '$(cat "$tmp/x_print.run")'"
    fi
else
    report_bad "print macro" "$msg"
fi

if msg=$(lower_run x_print_types ok_print_types.sc); then
    if [ "$(cat "$tmp/x_print_types.run")" = "$(printf '42\nhello')" ]; then
        report_ok "print macro by type: a number prints 42 and a string prints hello"
    else
        report_bad "print macro by type" "output is '$(cat "$tmp/x_print_types.run")'"
    fi
else
    report_bad "print macro by type" "$msg"
fi

if msg=$(lower_run x_macro ok_macro.sc); then
    if [ "$(cat "$tmp/x_macro.run")" = "42" ]; then
        report_ok "expr macro: twice(21) splices to 21 + 21 and prints 42"
    else
        report_bad "expr macro" "output is '$(cat "$tmp/x_macro.run")'"
    fi
else
    report_bad "expr macro" "$msg"
fi

if msg=$(lower_run x_ctloops ok_ct_loops.sc); then
    if [ "$(cat "$tmp/x_ctloops.run")" = "1" ]; then
        report_ok "compile-time loops: break, continue, compound operators and a tail value (G6)"
    else
        report_bad "compile-time loops" "output is '$(cat "$tmp/x_ctloops.run")'"
    fi
else
    report_bad "compile-time loops" "$msg"
fi

if expect_err x_error_rt err_error_runtime.sc && grep -qF "error() is compile-time code" "$tmp/x_error_rt.err"; then
    report_ok "error() in runtime code is a diagnostic"
else
    report_bad "error() in runtime code" "$(cat "$tmp/x_error_rt.err" 2>/dev/null)"
fi

echo "M4 tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
