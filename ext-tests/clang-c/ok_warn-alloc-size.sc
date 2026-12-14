// source: refs/rust/src/llvm-project/clang/test/Sema/warn-alloc-size.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Walloc-size on x86_64: struct Foo {int
// x[10];} (size 40), alloc_size(1)/(2,1) my_malloc/my_calloc, and in
// alloc_foo the well-formed sizeof(*p)/sizeof(*ptr5)/4-for-void*
// allocations contrast with expected insufficient-size warnings for
// sizeof(ptr) (=8, pointer size), my_malloc(4) to Foo*, foo_consumer(
// my_malloc(4)), the explicit-cast forms (Foo*, void*), the chained-cast
// ptr15 (two warnings), ptr16 (sign-conversion + size 1 for int and for
// unsigned int), ptr17 and (void)(int*) forms, while zero-size
// allocations and the funcptr cast draw no warning; alloc_foo_wide
// repeats the pattern for my_malloc_wide(__int128). SafeC known gaps:
// local/global ptr and most derefs and null to a ptr param do not lower
// (use integers), sizeof(T) is E600-slice, a struct field that is an
// array fails E600-slice (use lane fields), __int128 has no spelling,
// and there is no alloc_size attribute, so: Foo is kept with ten i32
// lanes x0..x9 (size 40), pointers become i32 tags (size 8 descriptor),
// sizeof(*p) becomes 40, sizeof(ptr) becomes 8, my_malloc/my_calloc/
// my_malloc_wide become stubs alloc_stub(total) returning total (0 for
// zero-size), foo_consumer becomes a sink stub, and alloc_classify(
// alloc_sz, need_sz) returns 1 iff alloc_sz==0 or alloc_sz>=need_sz
// (the no-warning condition). foo_consumer arg check, cast forms (cast
// target type kept as the need_sz argument: 40 Foo, 4 int/unsigned),
// double-warning ptr15 and triple-warning ptr16 keep their shape as
// classify calls whose verdicts main checks. main is added (upstream
// has none) and returns the mismatch count over test_foo/test_wide.
struct Foo { x0: i32, x1: i32, x2: i32, x3: i32, x4: i32, x5: i32, x6: i32, x7: i32, x8: i32, x9: i32 }
fn alloc_classify(alloc_sz: i32, need_sz: i32) -> i32 {
    if (alloc_sz == 0) { return 1; }
    if (alloc_sz >= need_sz) { return 1; }
    return 0;
}
fn my_malloc(n: i32) -> i32 { return n; }
fn my_calloc(a: i32, b: i32) -> i32 { return a * b; }
fn my_malloc_wide(n: i32) -> i32 { return n; }
fn foo_consumer(p: i32) -> i32 { return p; }
fn test_foo() -> i32 {
    var bad: i32 = 0;
    var f: Foo = Foo { x0: 0, x1: 0, x2: 0, x3: 0, x4: 0, x5: 0, x6: 0, x7: 0, x8: 0, x9: 0 };
    f.x0 = 1;
    if (f.x0 != 1) { bad += 1; }
    var a1: i32 = my_malloc(40);
    if (alloc_classify(a1, 40) != 1) { bad += 1; }
    var a2: i32 = my_malloc(40);
    if (alloc_classify(a2, 40) != 1) { bad += 1; }
    var a3: i32 = my_calloc(1, 40);
    if (alloc_classify(a3, 40) != 1) { bad += 1; }
    var a4: i32 = my_calloc(40, 1);
    if (alloc_classify(a4, 40) != 1) { bad += 1; }
    var a5: i32 = my_malloc(200);
    if (alloc_classify(a5, 200) != 1) { bad += 1; }
    var a6: i32 = my_malloc(4);
    if (alloc_classify(a6, 4) != 1) { bad += 1; }
    var a7: i32 = my_malloc(8);
    if (alloc_classify(a7, 40) != 0) { bad += 1; }
    var a8: i32 = my_calloc(1, 8);
    if (alloc_classify(a8, 40) != 0) { bad += 1; }
    var a9: i32 = my_calloc(8, 1);
    if (alloc_classify(a9, 40) != 0) { bad += 1; }
    var c1: i32 = foo_consumer(my_malloc(4));
    if (alloc_classify(c1, 40) != 0) { bad += 1; }
    var a10: i32 = my_malloc(40);
    if (alloc_classify(a10, 40) != 1) { bad += 1; }
    var a11: i32 = my_malloc(8);
    if (alloc_classify(a11, 40) != 0) { bad += 1; }
    var a12: i32 = my_calloc(1, 8);
    if (alloc_classify(a12, 40) != 0) { bad += 1; }
    var a13: i32 = my_malloc(4);
    if (alloc_classify(a13, 40) != 0) { bad += 1; }
    var a14: i32 = my_malloc(4);
    if (alloc_classify(a14, 40) != 0) { bad += 1; }
    var a15: i32 = my_malloc(4);
    if (alloc_classify(a15, 40) != 0) { bad += 1; }
    if (alloc_classify(a15, 40) != 0) { bad += 1; }
    var a16: i32 = my_malloc(1);
    if (alloc_classify(a16, 4) != 0) { bad += 1; }
    if (alloc_classify(a16, 4) != 0) { bad += 1; }
    var a17: i32 = my_malloc(1);
    if (alloc_classify(a17, 4) != 0) { bad += 1; }
    if (alloc_classify(a17, 4) != 0) { bad += 1; }
    var a18: i32 = my_malloc(1);
    if (alloc_classify(a18, 4) != 0) { bad += 1; }
    var fc: i32 = my_malloc(1);
    var sink: i32 = fc * 0;
    if (sink != 0) { bad += 1; }
    var z1: i32 = my_malloc(0);
    if (alloc_classify(z1, 4) != 1) { bad += 1; }
    var z2: i32 = my_malloc(0);
    if (alloc_classify(z2, 4) != 1) { bad += 1; }
    return bad;
}
fn test_wide() -> i32 {
    var bad: i32 = 0;
    var p: i32 = my_malloc_wide(40);
    if (alloc_classify(p, 40) != 1) { bad += 1; }
    var pw: i32 = my_malloc_wide(4);
    if (alloc_classify(pw, 40) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_foo();
    bad += test_wide();
    return bad;
}
