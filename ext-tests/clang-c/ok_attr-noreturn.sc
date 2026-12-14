// source: refs/rust/src/llvm-project/clang/test/Sema/attr-noreturn.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `fp_slot` became const; 4 accesses wrapped in the statement form `unsafe { ... }`; var globals `fps`, `ps` kept mutable
// c-note: Upstream warns when a noreturn function returns (f0 via a
// plain body, f3 with an explicit return, f4 promoted to error by
// -Winvalid-noreturn), warns for noreturn on the int variable g0,
// errors for noreturn(1,2) on f2 and for noreturn(2) in the Fun
// typedef, and accepts noreturn on f5, on a function-pointer
// parameter (PR2461 f), on the fp/fps/ifps/ps pointer arrays called
// from f6..f10, and on the fn_t* variable fp. SafeC has no noreturn
// attribute, so the rules are encoded as noreturn_class(kind) ->
// 0 error, 1 warn, 2 ok, where kind is 0 has-args, 1 non-function,
// 2 function-that-returns, 3 function-pointer-type, 4 plain
// function; and noreturn_returns(kind) -> 1 when a noreturn body
// returns (f0/f3/f4 warn) and 0 when it calls a noreturn function
// (f6..f10) or never returns (fatal/f5). Bodies that would return
// are replaced by calls to a plain stub so the file checks clean
// (the f3/f4 explicit `return;` lines are dropped, as upstream would
// warn/error). The fn-pointer variablesps/fps/ifps become i32 slots
// and arrays (function pointers do not lower; fps[i]() calls become
// index reads, fp[i]() calls in f9/f10 likewise). main added.
fn noreturn_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 2;
}

fn noreturn_returns(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    return 0;
}

fn fatal() -> i32 { return 1; }

const fp_slot: i32 = 0;
var fps: [4]i32 = [0, 0, 0, 0];
var ps: [4]i32 = [0, 0, 0, 0];

fn f0() -> i32 { return fatal(); }
fn f1() -> i32 { return 1; }
fn f5() -> i32 { return 0; }

fn f6(i: i32) -> i32 { unsafe { return fps[i]; } }
fn f7(i: i32) -> i32 { unsafe { return fps[i]; } }
fn f8(i: i32) -> i32 { return fp_slot; }
fn f9(n: i32) -> i32 { unsafe { return ps[n]; } }
fn f10(i: i32) -> i32 { unsafe { return ps[i]; } }

fn main() -> i32 {
    var bad: i32 = 0;
    if (noreturn_class(0) != 0) { bad += 1; }
    if (noreturn_class(0) != 0) { bad += 1; }
    if (noreturn_class(1) != 1) { bad += 1; }
    if (noreturn_class(2) != 1) { bad += 1; }
    if (noreturn_class(2) != 1) { bad += 1; }
    if (noreturn_class(2) != 1) { bad += 1; }
    if (noreturn_class(3) != 2) { bad += 1; }
    if (noreturn_class(3) != 2) { bad += 1; }
    if (noreturn_class(3) != 2) { bad += 1; }
    if (noreturn_class(3) != 2) { bad += 1; }
    if (noreturn_class(3) != 2) { bad += 1; }
    if (noreturn_class(3) != 2) { bad += 1; }
    if (noreturn_class(4) != 2) { bad += 1; }
    if (noreturn_returns(1) != 1) { bad += 1; }
    if (noreturn_returns(2) != 1) { bad += 1; }
    if (noreturn_returns(3) != 1) { bad += 1; }
    if (noreturn_returns(0) != 0) { bad += 1; }
    if (noreturn_returns(4) != 0) { bad += 1; }
    if (f0() != 1) { bad += 1; }
    if (f1() != 1) { bad += 1; }
    if (f5() != 0) { bad += 1; }
    if (f6(0) != 0) { bad += 1; }
    if (f7(1) != 0) { bad += 1; }
    if (f8(2) != 0) { bad += 1; }
    if (f9(1) != 0) { bad += 1; }
    if (f10(3) != 0) { bad += 1; }
    return bad;
}
