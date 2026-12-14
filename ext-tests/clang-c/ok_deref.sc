// source: refs/rust/src/llvm-project/clang/test/Sema/deref.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `cv1`/`cv2`/`cv3` became const; refreshed the stale "derefs do not lower" c-note
// c-note: upstream is -pedantic -verify for &*x on an incomplete struct
// pointer, a ptr-to-unsized-array typedef, and void* (the last two warn).
// None of those types exists in SafeC and an initialiser `&*null` would
// also be a run-time trap, so every pointer here becomes an i32 handle
// (0 = null) and &*x folds to the handle itself; foo4/foo5/foo6 returning
// &cv become returning the extern's read-only handle 0. `struct b;` is an
// incomplete declaration upstream, which SafeC cannot spell at item level,
// so it becomes a definition with one placeholder field. The void*
// indirection warnings are dropped as they were warnings on the illegal
// shape. main added; C has none.
struct b { f: i32 }
const cv1: i32 = 0;
const cv2: i32 = 0;
const cv3: i32 = 0;
fn foo() -> i32 {
    var x: i32 = 0;
    var y: i32 = x;
    return y;
}
fn foo2() -> i32 {
    var x: i32 = 0;
    var y: i32 = x;
    return y;
}
fn foo3() -> i32 {
    var x: i32 = 0;
    var y: i32 = x;
    return y;
}
fn foo4() -> i32 { return cv1; }
fn foo5() -> i32 { return cv2; }
fn foo6() -> i32 { return cv3; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 0) { bad += 1; }
    if (foo2() != 0) { bad += 1; }
    if (foo3() != 0) { bad += 1; }
    if (foo4() != 0) { bad += 1; }
    if (foo5() != 0) { bad += 1; }
    if (foo6() != 0) { bad += 1; }
    return bad;
}
