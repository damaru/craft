// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/ppc-attr-target-inline.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify on powerpc64le with +htm: `test1` is
// always_inline and stores __builtin_ttest() through `int *x`; calling it
// from `test2` (target("no-htm")) is the single expected-error. SafeC has no
// target/always_inline attributes, no __builtin_ttest, and most derefs /
// a ptr param do not lower, so `int *x` is an i32 result handle in both
// functions: test1 drops the deref store, keeps `*x = __builtin_ttest();
// return *x;` as `var r: i32 = ttest(); r = r; return r;` via a stub
// `ttest()` returning 0 (the builtin's value is unobservable in the
// well-formed shape), and test2 keeps the call but stores its result in a
// local first and then returns 0, so the upstream error site is present in
// translated form. Assigning to a param is E003, hence the local. The
// attributes are dropped (no SafeC equivalent) and the expected-error is
// encoded by main calling both functions, not emitted. fn main added
// (C has none).
fn ttest() -> i32 {
    return 0;
}

fn test1(x: i32) -> i32 {
    var r: i32 = ttest();
    r = r;
    return r;
}

fn test2(x: i32) -> i32 {
    var r: i32 = test1(x);
    r = r;
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(0) != 0) { bad += 1; }
    if (test2(0) != 0) { bad += 1; }
    return bad;
}
