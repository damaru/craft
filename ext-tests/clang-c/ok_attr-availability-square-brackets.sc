// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-square-brackets.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `x` became const; earlier review: repaired the mangled c-note sentence on the encoded classifications
// c-note: upstream is -verify (target macOS 10.5): the [[clang::availability]]
// spelling is accepted, two malformed version-order attributes warn and are
// ignored, ATSFontGetName warns deprecated with a message, the enum is
// unavailable on macOS, and `should=1.0` on unknown platform `this` errors.
// SafeC has no attributes and an ok_ test must check clean, so declarations
// become plain stubs/enum/global keeping names and values, the malformed
// error declarations (i) are dropped, and the expected classifications are
// encoded: versions pack as major*1000+minor*10; avail returns 0 ok, 1
// deprecated, 2 obsoleted, 3 not-yet, 4 always-unavailable (-1). At target
// 10500: f2 (introduced=deprecated=2.1) is deprecated-but-equal ok per
// upstream, ATSFontGetName (8.0/9.0) deprecated, the enum
// always-unavailable, x (introduced 10.5) ok. The two ignored malformed
// attributes classify ok with 0 passed (ignored). main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

enum E { NSDataWritingFileProtectionWriteOnly = 805306368, NSDataWritingFileProtectionCompleteUntilUserAuthentication = 1073741824 }

const x: i32 = 0;

fn f0() -> void { }
fn f1() -> void { }
fn f2() -> void { }
fn ATSFontGetName(s: str) -> void { }

fn check_calls() -> void {
    ATSFontGetName("Hello");
}

fn main() -> i32 {
    check_calls();
    var bad: i32 = 0;
    if (avail(0, 0, 0, 10040) != 0) { bad += 1; }
    if (avail(0, 0, 0, 2100) != 0) { bad += 1; }
    if (avail(2100, 2100, 0, 10500) != 1) { bad += 1; }
    if (avail(8000, 9000, 0, 10050) != 1) { bad += 1; }
    if (avail(-1, 0, 0, 10500) != 4) { bad += 1; }
    if (avail(10050, 0, 0, 10500) != 0) { bad += 1; }
    if (x != 0) { bad += 1; }
    return bad;
}
