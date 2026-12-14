// source: refs/rust/src/llvm-project/clang/test/Sema/warn-free-nonheap-object.c
// tags: sema
// review: fixed E401 migration: GI became const; warning count corrected from 5 to 6 (upstream warns on GI, SI, I, A, &A and &s.I)
// c-note: upstream is -Wfree-nonheap-object -verify: free() of a known
// non-heap object warns for &GI (global), &SI (static local), &I
// (local), A and &A (local array) and &s.I (member), but not for
// free(P) where P = &I (FIXME: needs control-flow analysis), not for
// a malloc(8) result, and not for s.P (unknown pointee). SafeC gaps:
// local/global ptr, most dereferences and &x do not lower (use
// integers), so every pointer becomes an i32 kind tag (1 = known
// non-heap object, 0 = heap allocation, 2 = unknown / control-flow
// alias) and free() becomes free_stub(kind) returning 1 iff the tag
// is 1 (the warning condition); malloc becomes malloc_stub() -> 0
// (heap tag); struct S keeps P as an i32 lane (a ptr field does not
// lower) holding the unknown tag 2; `int *P = &I` aliasing becomes
// p_tag = 2, which correctly reproduces the missing FIXME diagnostic;
// the static local SI and the bare blocks flatten to plain locals in
// sequence; `test` is reserved in SafeC so the function is test_fn.
// test_fn() keeps every upstream free() call in order and returns the
// warning count (6: GI, SI, I, A, &A and &s.I). main is added (upstream
// has none) and checks it, plus the heap/unknown cases that must stay
// silent.
struct S { I: i32, P: i32 }
const GI: i32 = 0;
fn malloc_stub(n: i32) -> i32 { return 0; }
fn free_stub(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    return 0;
}
fn test_fn() -> i32 {
    var n: i32 = 0;
    var gi_tag: i32 = 1;
    if (free_stub(gi_tag) != 0) { n += 1; }
    var si: i32 = 0;
    var si_tag: i32 = 1;
    if (free_stub(si_tag) != 0) { n += 1; }
    var i_val: i32 = 0;
    var i_tag: i32 = 1;
    if (free_stub(i_tag) != 0) { n += 1; }
    var p_tag: i32 = 2;
    if (free_stub(p_tag) != 0) { n += 1; }
    var p_heap: i32 = malloc_stub(8);
    if (free_stub(p_heap) != 0) { n += 1; }
    var a: [4]i32 = [0, 1, 2, 3];
    var a_tag: i32 = 1;
    if (free_stub(a_tag) != 0) { n += 1; }
    if (free_stub(a_tag) != 0) { n += 1; }
    var s: S = S { I: 0, P: 2 };
    var si_member_tag: i32 = 1;
    if (free_stub(si_member_tag) != 0) { n += 1; }
    if (free_stub(s.P) != 0) { n += 1; }
    var sink: i32 = GI + si + i_val + a[0] + a[3] + s.I;
    if (sink == 999999) { n += 100; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test_fn() != 6) { bad += 1; }
    if (free_stub(1) != 1) { bad += 1; }
    if (free_stub(0) != 0) { bad += 1; }
    if (free_stub(2) != 0) { bad += 1; }
    if (malloc_stub(8) != 0) { bad += 1; }
    return bad;
}
