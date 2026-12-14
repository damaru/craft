// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-iosmac-infer-from-macos-no-sdk-settings.c
// tags: sema
// review: ok
// c-note: upstream has one run (target iOS 13.1 Mac Catalyst, no SDKSettings
// sysroot): a warning that macOS availability is ignored without a valid
// SDKSettings.json, on f0 only. SafeC has no availability attributes and an
// ok_ test must check clean, so the two declarations become plain stubs
// keeping names/signatures; there were no calls or definitions to keep.
// The ignored-without-SDKSettings classification is encoded: versions pack
// as major*1000+minor*10 (10.11=10010, 10.15=10015), avail returns 0 ok,
// 1 deprecated, 2 obsoleted, 3 not-yet, 4 always-unavailable; with the
// macOS attribute ignored both functions classify ok at any target (0
// passed for introduced), matching the upstream fall-through. main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

fn f0() -> void { }
fn f1() -> void { }

fn main() -> i32 {
    f0();
    f1();
    var bad: i32 = 0;
    if (avail(0, 0, 0, 10010) != 0) { bad += 1; }
    if (avail(0, 0, 0, 10015) != 0) { bad += 1; }
    return bad;
}
