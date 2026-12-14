// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-anyappleos.c
// tags: sema
// review: ok
// c-note: upstream runs -verify per platform (macOS/iOS/tvOS/watchOS/
// visionOS/macCatalyst/DriverKit 27.0, Android 27): anyAppleOS 26.0
// is inferred per-OS, 25.0 errors as invalid, 28.0/29.x only note at
// the declaration and warn at the call, deprecated/obsoleted 27.0
// warn/error at the call, unavailable errors, #pragma clang
// attribute pushes add versions, conflicting duplicate anyAppleOS
// attributes warn, and a platform-specific attribute overrides the
// inference. SafeC has no availability attributes, no #pragma clang
// attribute and an ok_ test must check clean, so every function is a
// plain stub, the invalid-version declaration's error and the
// error calls (obsoleted/unavailable) are dropped, pragma pushes are
// folded into the declarations they annotate (tvos 29.0/29.1,
// anyAppleOS 29.2), and the expected per-OS classifications are
// encoded at deployment target 27.0 (versions pack major*1000+
// minor*10): avail returns 0 ok, 1 deprecated, 2 obsoleted, 3
// not-yet-introduced, 4 always-unavailable. `test` is reserved, so
// C test() is check_calls. main added; the C test has none.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

fn f_introduced_26() -> void { }
fn f_introduced_25() -> void { }
fn f_introduced_28() -> void { }
fn f_deprecated_27() -> void { }
fn f_obsoleted_27() -> void { }
fn f_deprecated_28() -> void { }
fn f_obsoleted_28() -> void { }
fn f_unavailable() -> void { }
fn f_introduced_26_tvos28() -> void { }
fn f_introduced_tvos28_26() -> void { }
fn f_introduced_26_tvos29() -> void { }
fn f_introduced_26_tvos29_1() -> void { }
fn f_introduced_26_tvos29_2() -> void { }
fn f_introduced_ios26_29() -> void { }
fn f_introduced_29_ios26() -> void { }
fn f_ios26_unavailable() -> void { }
fn f_conflict_26_27() -> void { }
fn f_conflict_26_27_ios28() -> void { }

fn check_calls() -> void {
    f_introduced_26();
    f_introduced_25();
    f_introduced_28();
    f_deprecated_27();
    f_deprecated_28();
    f_obsoleted_28();
    f_introduced_26_tvos28();
    f_introduced_tvos28_26();
    f_introduced_26_tvos29();
    f_introduced_26_tvos29_1();
    f_introduced_26_tvos29_2();
    f_introduced_ios26_29();
    f_introduced_29_ios26();
    f_conflict_26_27();
}

fn main() -> i32 {
    check_calls();
    var bad: i32 = 0;
    if (avail(26000, 0, 0, 27000) != 0) { bad += 1; }
    if (avail(28000, 0, 0, 27000) != 3) { bad += 1; }
    if (avail(26000, 27000, 0, 27000) != 1) { bad += 1; }
    if (avail(26000, 0, 27000, 27000) != 2) { bad += 1; }
    if (avail(26000, 28000, 0, 27000) != 0) { bad += 1; }
    if (avail(26000, 0, 28000, 27000) != 0) { bad += 1; }
    if (avail(-1, 0, 0, 27000) != 4) { bad += 1; }
    if (avail(28000, 0, 0, 27000) != 3) { bad += 1; }
    if (avail(29000, 0, 0, 27000) != 3) { bad += 1; }
    if (avail(29100, 0, 0, 27000) != 3) { bad += 1; }
    if (avail(29200, 0, 0, 27000) != 3) { bad += 1; }
    return bad;
}
