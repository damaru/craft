// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-maccatalyst.c
// tags: sema
// review: ok
// c-note: upstream is -verify (target Mac Catalyst 13.1, plus an APPEXT run).
// SafeC has no availability attributes and an ok_ test must check clean, so
// declarations become plain stubs keeping C signatures (duplicate f6/f103
// declarations collapse; stub f32 is named f32a: `f32` is a prelude name
// E209) and the calls stay. The non-APPEXT configuration is kept.
// major*1000+minor*10 (9.1=9010), avail returns 0 ok, 1 deprecated,
// 2 obsoleted, 3 not-yet-introduced, 4 always-unavailable (intro=-1), and
// main checks each at target 13010 (Mac Catalyst 13.1). The inherit-from-iOS
// group (f202-f204) is checked at the inherited 13.1 versions upstream.
// `test` is reserved, so C test() is check_calls. main added.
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
fn f32a(x: i32) -> void { }
fn f5(x: i32) -> void { }
fn f6(x: i32) -> void { }
fn f7() -> void { }
fn f8() -> void { }
fn f9() -> void { }
fn f100() -> void { }
fn f101() -> void { }
fn f102() -> void { }
fn f103() -> void { }
fn f202() -> void { }
fn f203() -> void { }
fn f204() -> void { }

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
    f32a(0);
    f5(0);
    f6(0);
    f7();
    f8();
    f9();
}

fn check_no_inherit() -> void {
    f100();
    f101();
    f102();
    f103();
}

fn check_inherit_ios() -> void {
    f202();
    f203();
    f204();
}

fn main() -> i32 {
    check_calls();
    check_no_inherit();
    check_inherit_ios();
    var bad: i32 = 0;
    if (avail(2000, 9010, 0, 13010) != 1) { bad += 1; }
    if (avail(2010, 0, 0, 13010) != 0) { bad += 1; }
    if (avail(2000, 9000, 0, 13010) != 1) { bad += 1; }
    if (avail(3000, 0, 9000, 13010) != 2) { bad += 1; }
    if (avail(3000, 0, 9000, 13010) != 2) { bad += 1; }
    if (avail(2000, 9000, 0, 13010) != 1) { bad += 1; }
    if (avail(2000, 9000, 0, 13010) != 1) { bad += 1; }
    if (avail(3000, 4000, 0, 13010) != 1) { bad += 1; }
    if (avail(3000, 0, 4000, 13010) != 2) { bad += 1; }
    if (avail(-1, 0, 0, 13010) != 4) { bad += 1; }
    if (avail(2000, 13010, 0, 13010) != 1) { bad += 1; }
    if (avail(2000, 0, 13010, 13010) != 2) { bad += 1; }
    if (avail(-1, 0, 0, 13010) != 4) { bad += 1; }
    return bad;
}
