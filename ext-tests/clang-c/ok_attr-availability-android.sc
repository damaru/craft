// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-android.c
// tags: sema
// review: ok
// c-note: upstream runs -triple arm-linux-androideabi16 -fsyntax-only
// -verify (plus a -DWARN_PARTIAL -Wpartial-availability variant, resolved
// here to the base configuration): f2 warns deprecated at 16, f3 is only
// noted, f4 errors obsoleted in 16 and f5 errors unavailable on Android;
// enumerators foo/bar/bar1 carry availability attributes. SafeC has no
// availability attributes and an ok_ test must check clean, so functions
// are plain stubs, the two error calls (f4, f5) are dropped, the
// WARN_PARTIAL-only f3 warning block is dropped, and enumerator
// availability becomes plain enum values. Expected classifications are
// encoded: avail returns 0 ok, 1 deprecated, 2 obsoleted, 3
// not-yet-introduced, 4 always-unavailable (intro=-1); main checks each
// at target 16. `test` is reserved, so C test() is check_calls. main added.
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
enum E1 { foo }
enum E2 { bar }
enum E3 { bar1 }

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
}

fn main() -> i32 {
    check_calls();
    var bad: i32 = 0;
    if (avail(14, 19, 0, 16) != 0) { bad += 1; }
    if (avail(16, 0, 0, 16) != 0) { bad += 1; }
    if (avail(14, 16, 0, 16) != 1) { bad += 1; }
    if (avail(19, 0, 0, 16) != 3) { bad += 1; }
    if (avail(9, 11, 16, 16) != 2) { bad += 1; }
    if (avail(-1, 0, 0, 16) != 4) { bad += 1; }
    if ((E1.foo as i32) != 0) { bad += 1; }
    if ((E2.bar as i32) != 0) { bad += 1; }
    if ((E3.bar1 as i32) != 0) { bad += 1; }
    return bad;
}
