// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-iosmac-infer-from-macos.c
// tags: sema
// review: fixed removed the duplicated "main added." sentence from the c-note
// c-note: upstream is -verify (Mac Catalyst 13.1 target with a MacOSX11.0
// SDKSettings sysroot, plus an IOS14 run). SafeC has no availability
// attributes and an ok_ test must check clean, so declarations become plain
// stubs keeping names/signatures and the calls stay. The non-IOS14
// configuration is kept: macOS versions infer Mac Catalyst versions via the
// SDKSettings map upstream (10.11 -> 13.0, 10.12 deprecated -> 13.1,
// 10.15 obsoleted -> 13.1). Versions pack as major*1000+minor*10; avail
// returns 0 ok, 1 deprecated, 2 obsoleted, 3 not-yet, 4 always-unavailable;
// main checks at Mac Catalyst 13.1=13100: f2 deprecated (13.1), fObs
// obsoleted (13.1), f16 introduced macOS 11.0 -> 14.2 not-yet at 13.1 (stub
// named f16a: `f16` is a reserved primitive name E209), the rest ok. The
// IOS14-only f15_* block is dropped with its configuration. main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

fn f0() -> void { }
fn f1() -> void { }
fn f2() -> void { }
fn f3() -> void { }
fn f4() -> void { }
fn fAvail() -> void { }
fn f16a() -> void { }
fn fObs() -> void { }
fn fAPItoDepr() -> void { }
fn dontRemapFutureVers() -> void { }

fn check_usage() -> void {
    f0();
    f1();
    f2();
    f3();
    f4();
    fAvail();
    f16a();
    fObs();
    fAPItoDepr();
    dontRemapFutureVers();
}

fn main() -> i32 {
    check_usage();
    var bad: i32 = 0;
    if (avail(13000, 0, 0, 13100) != 0) { bad += 1; }
    if (avail(13000, 13100, 0, 13100) != 1) { bad += 1; }
    if (avail(13000, 0, 13100, 13100) != 2) { bad += 1; }
    if (avail(14200, 0, 0, 13100) != 3) { bad += 1; }
    if (avail(-1, 0, 0, 13100) != 4) { bad += 1; }
    return bad;
}
