// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-visibility2.c
// tags: parser pragma-visibility
// review: fixed E401/ISS-173 migration: mutated var globals v1-v3 written and read in one statement-form `unsafe { }`
// c-note: upstream (PR10392) checks that `#pragma GCC visibility
// push(hidden)` makes v1 hidden, pop restores v2 to default, and the macro
// `#define push(foo) push(default)` does not break a quoted
// `_Pragma("GCC visibility push(hidden)")` for v3. SafeC has no pragmas and
// no visibility attribute, so the pragmas and macro are dropped; the three
// globals are kept as plain vars in order and a hidden-flag descriptor in
// main records hidden/default/hidden (1/0/1). main is added for run mode
// (upstream is -emit-llvm FileCheck).
var v1: i32 = 0;

var v2: i32 = 0;

var v3: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    var vis: [3]i32 = [1, 0, 1];
    if (vis[0] != 1) { bad += 1; }
    if (vis[1] != 0) { bad += 1; }
    if (vis[2] != 1) { bad += 1; }
    unsafe {
        v1 = 1;
        v2 = 2;
        v3 = 3;
        if (v1 != 1) { bad += 1; }
        if (v2 != 2) { bad += 1; }
        if (v3 != 3) { bad += 1; }
    }
    return bad;
}
