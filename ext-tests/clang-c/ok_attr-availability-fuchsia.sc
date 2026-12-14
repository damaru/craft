// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-fuchsia.c
// tags: sema
// review: ok
// c-note: upstream runs -triple x86_64-unknown-fuchsia
// -ffuchsia-api-level=16 -verify (plus a FileCheck run with no level:
// no errors at all): f2 warns deprecated in Fuchsia 16, f3 (strict,
// introduced 19) and f4 (obsoleted 16) and f5 (unavailable) error,
// f6/f7 warn that a minor version was specified, f0/f1/f8 are clean.
// SafeC has no availability attributes and an ok_ test must check
// clean, so every function is a plain stub, the three error calls
// (f3, f4, f5) are dropped, and the expected classifications are
// encoded at api level 16: avail returns 0 ok, 1 deprecated,
// 2 obsoleted, 3 not-yet-introduced (strict), 4 always-unavailable.
// `test` is reserved, so C test() is check_calls. main added.
fn avail(intro: i32, depr: i32, obs: i32, strict: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (strict != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

fn f0(x: i32) -> void { }
fn f1(x: i32) -> void { }
fn f2(x: i32) -> void { }
fn f3(x: i32) -> void { }
fn f4(x: i32) -> void { }
fn f5(x: i32) -> void { }
fn f6(x: i32) -> void { }
fn f7(x: i32) -> void { }
fn f8(x: i32) -> void { }

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f8(0);
}

fn main() -> i32 {
    check_calls();
    var bad: i32 = 0;
    if (avail(14, 19, 0, 0, 16) != 0) { bad += 1; }
    if (avail(16, 0, 0, 0, 16) != 0) { bad += 1; }
    if (avail(14, 16, 0, 0, 16) != 1) { bad += 1; }
    if (avail(19, 0, 0, 1, 16) != 3) { bad += 1; }
    if (avail(9, 11, 16, 0, 16) != 2) { bad += 1; }
    if (avail(-1, 0, 0, 0, 16) != 4) { bad += 1; }
    if (avail(19, 0, 0, 0, 16) != 0) { bad += 1; }
    return bad;
}
