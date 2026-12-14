// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-swift.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `noSwiftGlobal1`, `noSwiftGlobal2`, `noSwiftGlobal3` became const
// c-note: upstream is -verify plus an AST-dump FileCheck run: Swift
// availability supports only unavailable/deprecated (with optional message),
// repeated declarations inherit earlier attributes, and introduced=5 warns.
// SafeC has no availability attributes and no AST dump, and an ok_ test must
// check clean, so the __has_feature guards are dropped and the three
// globals become plain item-level vars keeping names (noSwiftGlobal2, whose
// only content was the warning, is kept as a plain var; noSwiftGlobal3 as a
// plain var whose deprecation is encoded below). Classifications pack as
// major*1000+minor*10; avail returns 0 ok, 1 deprecated, 2 obsoleted,
// 3 not-yet, 4 always-unavailable (-1): noSwiftGlobal1 is always-unavailable
// on Swift, noSwiftGlobal2's introduced=5 is unsupported so ignored (ok),
// noSwiftGlobal3 is deprecated. main added.
fn avail(intro: i32, depr: i32, obs: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

const noSwiftGlobal1: i32 = 0;
const noSwiftGlobal2: i32 = 0;
const noSwiftGlobal3: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (avail(-1, 0, 0, 5000) != 4) { bad += 1; }
    if (avail(0, 0, 0, 5000) != 0) { bad += 1; }
    if (avail(0, 1, 0, 5000) != 1) { bad += 1; }
    if (noSwiftGlobal1 + noSwiftGlobal2 + noSwiftGlobal3 != 0) { bad += 1; }
    return bad;
}
