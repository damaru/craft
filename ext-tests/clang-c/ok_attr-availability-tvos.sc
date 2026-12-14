// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-tvos.c
// tags: sema
// review: ok
// c-note: upstream is -verify (target tvOS 13.0; also a USE_VERSION_MAP run).
// SafeC has no availability attributes and an ok_ test must check clean, so
// declarations become plain stubs keeping C signatures, mismatched duplicate
// declarations (f10's 19_0/17_0 pair, warning upstream) collapse to one fn,
// and the calls stay. Expected classifications are encoded: versions pack as
// major*1000+minor*10 (12.1=12010), avail returns 0 ok, 1 deprecated,
// 2 obsoleted, 3 not-yet-introduced, 4 always-unavailable (intro=-1), and
// main checks each at target 13000 (tvOS 13.0). The version-map branch is
// the #else config: f11 deprecated via iOS 9.3 with no map read as tvOS 9.3.
// `test` is reserved, so C test() functions are check_calls /
// check_tvos / check_without_version_map. main added.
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
fn f9(x: i32) -> void { }
fn f10(x: i32) -> void { }
fn f0_tvos(x: i32) -> void { }
fn f1_tvos(x: i32) -> void { }
fn f2_tvos(x: i32) -> void { }
fn f3_tvos(x: i32) -> void { }
fn f4_tvos(x: i32) -> void { }
fn f5_tvos(x: i32) -> void { }
fn f5_attr_reversed_tvos(x: i32) -> void { }
fn f5b_tvos(x: i32) -> void { }
fn f5c_tvos(x: i32) -> void { }
fn f6_tvos(x: i32) -> void { }
fn f11(x: i32) -> void { }

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
    f4(0);
    f5(0);
    f6(0);
}

fn check_transcribed() -> void {
    f9(0);
}

fn check_tvos() -> void {
    f0_tvos(0);
    f1_tvos(0);
    f2_tvos(0);
    f3_tvos(0);
    f4_tvos(0);
    f5_tvos(0);
    f5_attr_reversed_tvos(0);
    f5b_tvos(0);
    f5c_tvos(0);
    f6_tvos(0);
}

fn check_without_version_map() -> void {
    f11(0);
}

fn main() -> i32 {
    check_calls();
    check_transcribed();
    check_tvos();
    check_without_version_map();
    var bad: i32 = 0;
    if (avail(12000, 12010, 0, 13000) != 1) { bad += 1; }
    if (avail(12010, 0, 0, 13000) != 0) { bad += 1; }
    if (avail(12000, 13000, 0, 13000) != 1) { bad += 1; }
    if (avail(13000, 0, 0, 13000) != 0) { bad += 1; }
    if (avail(12000, 12010, 13000, 13000) != 2) { bad += 1; }
    if (avail(12000, 13000, 0, 13000) != 1) { bad += 1; }
    if (avail(12000, 13000, 0, 13000) != 1) { bad += 1; }
    if (avail(0, 9300, 0, 13000) != 1) { bad += 1; }
    return bad;
}
