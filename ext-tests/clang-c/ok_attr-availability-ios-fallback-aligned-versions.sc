// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-ios-fallback-aligned-versions.c
// tags: sema
// review: ok
// c-note: upstream expects no diagnostics across four RUN lines (iOS 26,
// watchOS 26, tvOS 26, visionOS 26 with an SDKSettings sysroot): calls under
// __builtin_available(iOS 19 / iOS 26) guards and an unguarded call to the
// iOS-26 API are all accepted via fallback version alignment. SafeC has no
// availability attributes and no __builtin_available, so the guards become
// plain if(1) blocks with the same calls, declarations become int stubs,
// and the fallback checks are encoded: versions pack as major*1000 (19=19000,
// 26=26000), avail returns 0 ok, 1 deprecated, 2 obsoleted, 3 not-yet.
// At the iOS 26 target both APIs classify ok and the unguarded iOS-26 call
// is ok, matching the expected-no-diagnostics outcome. main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

fn iOSExistingAPI() -> i32 { return 0; }
fn iOSExistingAPI2() -> i32 { return 0; }

fn check_availability() -> void {
    if (1 == 1) {
        iOSExistingAPI();
        iOSExistingAPI2();
    }
    if (1 == 1) {
        iOSExistingAPI();
        iOSExistingAPI2();
    }
    iOSExistingAPI2();
}

fn main() -> i32 {
    check_availability();
    var bad: i32 = 0;
    if (avail(19000, 0, 0, 26000) != 0) { bad += 1; }
    if (avail(26000, 0, 0, 26000) != 0) { bad += 1; }
    return bad;
}
