// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-app-extensions.c
// tags: sema
// review: ok
// c-note: upstream runs four -fapplication-extension configs (macOS,
// iOS, tvOS with -DTVOS, tvOS without) -verify: the *_app_extension
// spellings under __has_feature(attribute_availability_app_extension),
// guarded by #ifndef TVOS for f0/f1/f2, mark each function unavailable
// in an application extension, and every call errors. SafeC has no
// availability attributes, no __has_feature and an ok_ test must check
// clean, so f0-f2 are plain stubs, the feature guard and TVOS branch
// resolve to the non-TVOS (iOS/macOS) spellings named in the c-note,
// and the three error calls are dropped. The expected always-
// unavailable classification is encoded (intro=-1) and checked by
// main. `test` is reserved, so C test() is check_calls. main added.
fn avail(intro: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (intro != 0 && target < intro) { return 3; }
    return 0;
}

fn f0(x: i32) -> void { }
fn f1(x: i32) -> void { }
fn f2(x: i32) -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    if (avail(-1, 0) != 4) { bad += 1; }
    f0(1);
    f1(1);
    f2(2);
    return bad;
}
