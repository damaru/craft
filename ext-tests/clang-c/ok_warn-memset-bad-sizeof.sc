// source: refs/rust/src/llvm-project/clang/test/Sema/warn-memset-bad-sizeof.c
// tags: sema
// review: ok
// c-note: upstream expects NO diagnostics: `__auto_type dstptr = &s`
// deduces `S*`, so `memset(dstptr, 0, sizeof(s))` is the good call
// (no "bad sizeof" warning for a pointer argument, because the pointee
// is complete). SafeC known gaps: local/global ptr, most dereferences
// and null to a ptr param do not lower (use integers), `sizeof(T)` is
// E600-slice, `__auto_type`/`__SIZE_TYPE__` have no spelling, and a
// hand-declared memset over ptr/size_t cannot lower, so the pointee
// struct S {a} is kept as a real struct (its single i32 field is the
// whole object, size 4), `&s` becomes the integer tag 1 for "pointer
// to complete S", `sizeof(s)` becomes the literal 4, and memset
// becomes a stub fn taking (dst_tag, val, n) that returns 1 iff the
// tag names a complete pointee and n == 4 (the no-diagnostic
// condition) while zeroing through the lane. test() keeps its shape
// and returns that verdict. main is added (upstream has none) and
// checks test() == 1 plus the bad cases (incomplete tag 0, wrong
// size) that upstream's warning would have fired on.
struct S { a: i32 }
fn memset_stub(dst_tag: i32, val: i32, n: i32) -> i32 {
    if (dst_tag == 1 && n == 4 && val == 0) { return 1; }
    return 0;
}
fn test_fn() -> i32 {
    var s: S = S { a: 7 };
    var dst_tag: i32 = 1;
    s.a = 0;
    return memset_stub(dst_tag, 0, 4);
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test_fn() != 1) { bad += 1; }
    if (memset_stub(0, 0, 4) != 0) { bad += 1; }
    if (memset_stub(1, 0, 8) != 0) { bad += 1; }
    if (memset_stub(1, 1, 4) != 0) { bad += 1; }
    var s: S = S { a: 3 };
    s.a = 0;
    if (s.a != 0) { bad += 1; }
    return bad;
}
