// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/test.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES: none
//   - Test harness API (recoverable test expectations, distinct from std/assert
//     traps and distinct from M7 `by test(D)` property/law testing).
// ============================================================================

use rw = include(std/rw.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use io = include(std/io.sc);
use meta = include(std/meta.sc);

pub enum Outcome {
    Passed,
    Failed,
    Skipped,
    Crashed,
    NotRun,
}

pub struct Failure {
    pub at: meta.Location,
    pub msg: text.String,
}

pub struct TestCtx {
    failures: vec.Vec(Failure),
    skipped: bool,
    skip_reason: text.String,
}

pub fn TestCtx.new() -> TestCtx {
    return TestCtx {
        failures: vec.Vec.new(),
        skipped: false,
        skip_reason: text.String.new(),
    };
}

pub fn TestCtx.failed(self: &TestCtx) -> bool {
    return self.failures.len() > 0;
}

pub fn TestCtx.failure_count(self: &TestCtx) -> usize {
    return self.failures.len();
}

pub fn TestCtx.outcome(self: &TestCtx) -> Outcome {
    if self.failures.len() > 0 { return Outcome.Failed; }
    if self.skipped { return Outcome.Skipped; }
    return Outcome.Passed;
}

pub fn TestCtx.fail_at(self: ^TestCtx, msg: str, at: meta.Location) -> void {
    self.failures.push(Failure {
        at: at,
        msg: text.String.from_str(msg),
    });
}

pub fn TestCtx.skip(self: ^TestCtx, reason: str) -> void {
    self.skipped = true;
    self.skip_reason = text.String.from_str(reason);
}

// ---- Recoverable expectations ----

pub fn expect_at(ctx: ^TestCtx, cond: bool, msg: str, at: meta.Location) -> bool {
    if !cond {
        ctx.fail_at(msg, at);
        return false;
    }
    return true;
}

pub fn expect(ctx: ^TestCtx, cond: bool) -> bool {
    return expect_at(ctx, cond, "expectation failed", meta.Location { file: "", line: 0, col: 0 });
}

pub fn expect_msg(ctx: ^TestCtx, cond: bool, msg: str) -> bool {
    return expect_at(ctx, cond, msg, meta.Location { file: "", line: 0, col: 0 });
}

pub fn expect_eq(T: type, ctx: ^TestCtx, got: T, want: T) -> bool where PartialEq(T) {
    if !(got == want) {
        ctx.fail_at("expect_eq failed", meta.Location { file: "", line: 0, col: 0 });
        return false;
    }
    return true;
}

pub fn expect_ne(T: type, ctx: ^TestCtx, got: T, want: T) -> bool where PartialEq(T) {
    if got == want {
        ctx.fail_at("expect_ne failed", meta.Location { file: "", line: 0, col: 0 });
        return false;
    }
    return true;
}

pub fn expect_str_eq(ctx: ^TestCtx, got: str, want: str) -> bool {
    if got.len != want.len {
        ctx.fail_at("expect_str_eq: length mismatch", meta.Location { file: "", line: 0, col: 0 });
        return false;
    }
    var i: usize = 0;
    while i < got.len {
        if got[i] != want[i] {
            ctx.fail_at("expect_str_eq: byte mismatch", meta.Location { file: "", line: 0, col: 0 });
            return false;
        }
        i = i + 1;
    }
    return true;
}

pub fn expect_bytes_eq(ctx: ^TestCtx, got: []u8, want: []u8) -> bool {
    if got.len != want.len {
        ctx.fail_at("expect_bytes_eq: length mismatch", meta.Location { file: "", line: 0, col: 0 });
        return false;
    }
    var i: usize = 0;
    while i < got.len {
        if got[i] != want[i] {
            ctx.fail_at("expect_bytes_eq: byte mismatch", meta.Location { file: "", line: 0, col: 0 });
            return false;
        }
        i = i + 1;
    }
    return true;
}

pub fn expect_ok(T: type, E: type, ctx: ^TestCtx, r: Result(T, E)) -> bool {
    match r {
        Ok(_) => { return true; }
        Err(_) => {
            ctx.fail_at("expect_ok: got Err", meta.Location { file: "", line: 0, col: 0 });
            return false;
        }
    }
}

pub fn expect_err(T: type, E: type, ctx: ^TestCtx, r: Result(T, E)) -> bool {
    match r {
        Err(_) => { return true; }
        Ok(_) => {
            ctx.fail_at("expect_err: got Ok", meta.Location { file: "", line: 0, col: 0 });
            return false;
        }
    }
}

pub fn expect_some(T: type, ctx: ^TestCtx, o: Option(T)) -> bool {
    match o {
        Some(_) => { return true; }
        None => {
            ctx.fail_at("expect_some: got None", meta.Location { file: "", line: 0, col: 0 });
            return false;
        }
    }
}

pub fn expect_none(T: type, ctx: ^TestCtx, o: Option(T)) -> bool {
    match o {
        None => { return true; }
        Some(_) => {
            ctx.fail_at("expect_none: got Some", meta.Location { file: "", line: 0, col: 0 });
            return false;
        }
    }
}

// ---- Spec-named check/require/fail/skip helpers (P2) ----

pub fn check_at(cond: bool, msg: str, at: meta.Location) -> bool {
    const _ = at;
    if !cond {
        return false;
    }
    return true;
}

pub fn check_eq_at(T: type, got: &T, want: &T, at: meta.Location) -> bool where PartialEq(T) {
    const _ = at;
    if !(got == want) { return false; }
    return true;
}

pub fn expect_near(got: f64, want: f64, eps: f64) -> bool {
    if got != got || want != want { return false; }
    var d: f64 = got - want;
    if d < 0.0 { d = 0.0 - d; }
    return d <= eps;
}

pub fn fail(msg: str) -> void {
    trap(msg);
}

pub fn skip(reason: str) -> void {
    const _ = reason;
}

pub fn require(cond: bool, msg: str) -> void {
    if !cond { trap(msg); }
}

pub fn require_eq(T: type, got: &T, want: &T) -> void where PartialEq(T) {
    if !(got == want) { trap("require_eq failed"); }
}

pub fn require_ne(T: type, got: &T, want: &T) -> void where PartialEq(T) {
    if got == want { trap("require_ne failed"); }
}

pub fn require_str_eq(got: str, want: str) -> void {
    if got.len != want.len { trap("require_str_eq failed"); }
    var i: usize = 0;
    while i < got.len {
        if got[i] != want[i] { trap("require_str_eq failed"); }
        i = i + 1;
    }
}

pub fn require_bytes_eq(got: []u8, want: []u8) -> void {
    if got.len != want.len { trap("require_bytes_eq failed"); }
    var i: usize = 0;
    while i < got.len {
        if got[i] != want[i] { trap("require_bytes_eq failed"); }
        i = i + 1;
    }
}

pub fn require_near(got: f64, want: f64, eps: f64) -> void {
    if !expect_near(got, want, eps) { trap("require_near failed"); }
}

pub fn require_some(T: type, o: Option(T)) -> T {
    match o {
        Some(v) => { return v; }
        None => { trap("require_some failed"); }
    }
}

pub fn require_ok(T: type, E: type, r: Result(T, E)) -> T {
    match r {
        Ok(v) => { return v; }
        Err(_) => { trap("require_ok failed"); }
    }
}

pub fn require_err(T: type, E: type, r: Result(T, E)) -> E {
    match r {
        Ok(_) => { trap("require_err failed"); }
        Err(e) => { return e; }
    }
}

var CURRENT_SEED: u64 = 6556893787928215774;

pub fn seed() -> u64 {
    unsafe { return CURRENT_SEED; }
}

// ---- Reporting ----

pub struct TestCase {
    pub name: str(static),
    pub file: str(static),
    pub line: u32,
    pub run: (^TestCtx) -> void,
}

pub struct RunOpts {
    pub list_only: bool,
    pub seed: u64,
}

const DEFAULT_SEED: u64 = 6556893787928215774;

pub fn default_opts() -> RunOpts {
    return RunOpts { list_only: false, seed: DEFAULT_SEED };
}

pub fn report(name: str, outcome: Outcome, ctx: &TestCtx) -> void {
    var out: io.Stdout = io.stdout();
    match outcome {
        Outcome.Passed  => { const _ = rw.write_str(^out, "ok   "); }
        Outcome.Failed  => { const _ = rw.write_str(^out, "FAIL "); }
        Outcome.Skipped => { const _ = rw.write_str(^out, "skip "); }
        Outcome.Crashed => { const _ = rw.write_str(^out, "CRSH "); }
        Outcome.NotRun  => { const _ = rw.write_str(^out, "---- "); }
    }
    const _ = rw.write_str(^out, name);
    const _ = rw.write_str(^out, "\n");
    const n: usize = ctx.failures.len();
    var i: usize = 0;
    while i < n {
        const f: &Failure = ctx.failures.get_ref(i);
        const _ = rw.write_str(^out, "  # ");
        if f.at.file.len > 0 {
            const _ = rw.write_str(^out, f.at.file);
            const _ = rw.write_str(^out, ": ");
        }
        const _ = rw.write_str(^out, f.msg.as_str());
        const _ = rw.write_str(^out, "\n");
        i = i + 1;
    }
}

fn push_usize(out: ^text.String, v: usize) -> void {
    var digits: [20]u8;
    var n: usize = 0;
    var x: usize = v;
    if x == 0 { out.push_byte(48); return; }
    while x > 0 {
        digits[n] = ((x % 10) + 48) as u8;
        n = n + 1;
        x = x / 10;
    }
    while n > 0 {
        n = n - 1;
        out.push_byte(digits[n]);
    }
}

pub fn report_tap(idx: usize, name: str, outcome: Outcome, ctx: &TestCtx) -> void {
    var line: text.String = text.String.new();
    match outcome {
        Outcome.Passed  => { line.push_str("ok "); }
        Outcome.Failed  => { line.push_str("not ok "); }
        Outcome.Skipped => { line.push_str("ok "); }
        Outcome.Crashed => { line.push_str("not ok "); }
        Outcome.NotRun  => { line.push_str("not ok "); }
    }
    push_usize(^line, idx);
    line.push_str(" - ");
    line.push_str(name);
    if outcome == Outcome.Skipped {
        line.push_str(" # SKIP ");
        line.push_str(ctx.skip_reason.as_str());
    } else if outcome == Outcome.Crashed {
        line.push_str(" # CRASHED");
    }
    io.println(line.as_str());
    const n: usize = ctx.failures.len();
    var i: usize = 0;
    while i < n {
        const f: &Failure = ctx.failures.get_ref(i);
        var fline: text.String = text.String.from_str("  # ");
        if f.at.file.len > 0 {
            fline.push_str(f.at.file);
            fline.push_str(": ");
        }
        fline.push_str(f.msg.as_str());
        io.println(fline.as_str());
        i = i + 1;
    }
}

pub fn run_all(cases: []TestCase, opts: RunOpts) -> i32 {
    unsafe { CURRENT_SEED = opts.seed; }
    if !opts.list_only {
        io.println("TAP version 13");
        var plan: text.String = text.String.from_str("1..");
        push_usize(^plan, cases.len);
        io.println(plan.as_str());
    }
    var failed: usize = 0;
    var i: usize = 0;
    while i < cases.len {
        const tc: TestCase = cases[i];
        if opts.list_only {
            io.println(tc.name);
        } else {
            var ctx: TestCtx = TestCtx.new();
            const f: (^TestCtx) -> void = tc.run;
            f(^ctx);
            const oc: Outcome = ctx.outcome();
            report_tap(i + 1, tc.name, oc, &ctx);
            match oc {
                Outcome.Failed  => { failed = failed + 1; }
                Outcome.Crashed => { failed = failed + 1; }
                _ => { }
            }
        }
        i = i + 1;
    }
    if failed > 0 { return 1; }
    return 0;
}
