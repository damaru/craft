// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-driverkit.c
// tags: sema
// review: ok
// c-note: upstream runs -triple x86_64-apple-driverkit20.0 -verify:
// f0/f2/f5/f6 warn deprecated in DriverKit 20.0, f4 errors obsoleted
// in 20.0, f1/f3/f7 are clean. SafeC has no availability attributes and
// an ok_ test must check clean, so every function is a plain stub
// keeping its C signature, the error call f4(0) is dropped, and the
// expected classifications are encoded: versions pack as
// major*1000+minor*10 (19.5=19500, 10.5=10500), avail returns 0 ok,
// 1 deprecated, 2 obsoleted, 3 not-yet-introduced; main checks each at
// target 20000 (DriverKit 20.0). `test` is reserved, so C test() is
// check_calls. main added; the C test has none.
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
fn f7(x: i32) -> void { }

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
    f5(0);
    f6(0);
    f7(0);
}

fn main() -> i32 {
    check_calls();
    var bad: i32 = 0;
    if (avail(19000, 20000, 0, 20000) != 1) { bad += 1; }
    if (avail(20000, 0, 0, 20000) != 0) { bad += 1; }
    if (avail(19000, 19500, 20000, 20000) != 2) { bad += 1; }
    if (avail(19000, 20000, 0, 20000) != 1) { bad += 1; }
    if (avail(19000, 0, 0, 20000) != 0) { bad += 1; }
    return bad;
}
