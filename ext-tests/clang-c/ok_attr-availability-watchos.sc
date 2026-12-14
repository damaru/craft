// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-watchos.c
// tags: sema
// review: fixed c-note: three unavailable calls dropped, f6 is silent upstream
// c-note: upstream runs -triple arm64-apple-watchos4.0 with -verify (plus a
// USE_VERSION_MAP variant, resolved here to the no-map branch: iOS 10.3.1
// maps to watchOS 3.3.1, not 3.2). Calls to f0/f2/f5/f7/f9 and the
// *_watchos twins warn as deprecated; f4/f4_watchos/f8 error as unavailable
// (obsoleted in watchOS); f6 is silent (an ios-only attribute does not map
// to watchOS); f5_watchos and f5_attr_reversed_watchos are
// silent because an explicit watchos attribute stops ios mapping to
// watchOS; f6_watchos is redeclared with introduced and warns. SafeC has no
// availability attribute, so all functions are plain fns, the three
// unavailable calls (f4, f8, f4_watchos) are dropped, and every other call
// is kept. main is added for run mode; the C test has none.
fn f0(x: i32) -> void { }
fn f1(x: i32) -> void { }
fn f2(x: i32) -> void { }
fn f3(x: i32) -> void { }
fn f4(x: i32) -> void { }
fn f5(x: i32) -> void { }
fn f6(x: i32) -> void { }
fn f7(x: i32) -> void { }
fn f8(x: i32) -> void { }
fn f9(x: i32) -> void { }
fn f0_watchos(x: i32) -> void { }
fn f1_watchos(x: i32) -> void { }
fn f2_watchos(x: i32) -> void { }
fn f3_watchos(x: i32) -> void { }
fn f4_watchos(x: i32) -> void { }
fn f5_watchos(x: i32) -> void { }
fn f5_attr_reversed_watchos(x: i32) -> void { }
fn f5b_watchos(x: i32) -> void { }
fn f5c_watchos(x: i32) -> void { }
fn f6_watchos(x: i32) -> void { }
fn deprecatedAfterIntroduced() -> void { }

fn test_watchos() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
    f5(0);
    f6(0);
    f7(0);
}

fn test_watchos2() -> void {
    f0_watchos(0);
    f1_watchos(0);
    f2_watchos(0);
    f3_watchos(0);
    f5_watchos(0);
    f5_attr_reversed_watchos(0);
    f5b_watchos(0);
    f5c_watchos(0);
    f6_watchos(0);
}

fn test_ios_map() -> void {
    deprecatedAfterIntroduced();
}

fn test_without_version_map() -> void {
    f9(0);
}

fn main() -> i32 {
    test_watchos();
    test_watchos2();
    test_ios_map();
    test_without_version_map();
    return 0;
}
