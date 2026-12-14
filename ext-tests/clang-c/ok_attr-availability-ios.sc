// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-ios.c
// tags: sema
// review: ok
// c-note: upstream is -verify (target iOS 3.0): calls to f0/f2/f5/f6 warn
// deprecated, f4 errors obsoleted, and f7's `environment=e` parameter errors.
// SafeC has no availability attributes and an ok_ test must check clean, so
// every declaration is a plain stub with its C signature (f7, whose only
// content was the error, is dropped) and the calls stay. The expected
// classification is encoded instead: versions pack as major*1000+minor*10
// (2.1=2100), `avail` returns 0 ok, 1 deprecated, 2 obsoleted-unavailable,
// 3 not-yet-introduced, 4 always-unavailable (intro=-1), and main checks
// each function at target 3000 (iOS 3.0) against the upstream diagnostic.
// `test` is reserved in SafeC, so the C test() is check_calls. main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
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

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
    f4(0);
    f5(0);
    f6(0);
}

fn main() -> i32 {
    check_calls();
    var bad: i32 = 0;
    if (avail(2000, 2100, 0, 3000) != 1) { bad += 1; }
    if (avail(2100, 0, 0, 3000) != 0) { bad += 1; }
    if (avail(2000, 3000, 0, 3000) != 1) { bad += 1; }
    if (avail(3000, 0, 0, 3000) != 0) { bad += 1; }
    if (avail(2000, 2100, 3000, 3000) != 2) { bad += 1; }
    if (avail(2000, 3000, 0, 3000) != 1) { bad += 1; }
    if (avail(2000, 3000, 0, 3000) != 1) { bad += 1; }
    return bad;
}
