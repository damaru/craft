// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-ios-aligned-versions.c
// tags: sema
// review: ok
// c-note: upstream is -verify across three runs (iOS 26 NEW, iOS 18 + app
// extension, iOS 18). SafeC has no availability attributes and an ok_ test
// must check clean, so declarations become plain stubs keeping names, the
// duplicate declaration+definition pairs collapse to one definition each,
// and the calls stay. The iOS 26 (NEW) configuration is kept: at target 26
// fNew/fAppExt (aligned 19 -> 26) are ok, fDep deprecated, fObs obsoleted.
// Versions pack as major*1000 (19=19000, 26=26000, 27=27000); avail returns
// 0 ok, 1 deprecated, 2 obsoleted, 3 not-yet, 4 always-unavailable. The
// iOS 19/26 __builtin_available guards become plain if(1) blocks, and
// evenNewer (introduced 27) encodes not-yet at 26 as upstream warns.
// Mismatched fMatchErr/fAppExtErr duplicate declarations collapse to one fn.
// main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

fn fNew1() -> void { }
fn fNew() -> void { }
fn fDep() -> void { }
fn fObs() -> void { }
fn fAppExt() -> void { }
fn fMatchErr() -> void { }
fn fAppExtErr() -> void { }
fn fNew2() -> void { }
fn fNew3() -> void { }
fn evenNewer() -> void { }

fn check_versions() -> void {
    fNew1();
    fNew();
    fDep();
    fObs();
    fAppExt();
}

fn check_availability() -> void {
    if (1 == 1) {
        fNew2();
        fNew3();
    }
    if (1 == 1) {
        fNew2();
        fNew3();
    }
    fNew2();
    evenNewer();
}

fn main() -> i32 {
    check_versions();
    check_availability();
    var bad: i32 = 0;
    if (avail(26000, 0, 0, 26000) != 0) { bad += 1; }
    if (avail(26000, 0, 0, 26000) != 0) { bad += 1; }
    if (avail(0, 26000, 0, 26000) != 1) { bad += 1; }
    if (avail(0, 0, 26000, 26000) != 2) { bad += 1; }
    if (avail(26000, 0, 0, 26000) != 0) { bad += 1; }
    if (avail(26000, 0, 0, 26000) != 0) { bad += 1; }
    if (avail(19000, 0, 0, 26000) != 0) { bad += 1; }
    if (avail(27000, 0, 0, 26000) != 3) { bad += 1; }
    return bad;
}
