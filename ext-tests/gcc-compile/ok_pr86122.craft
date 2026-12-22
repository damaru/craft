// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr86122.c
// tags: portable c99 needs-cpp
// c-note: _Complex int is represented as a struct pair (re, im); only
// c-note: _Complex += scalar is used, so the additions touch re. The
// c-note: __INT_MAX__ macro is folded to 2147483647.
struct Cx {
    re: i32,
    im: i32
}
fn foo(x: Cx) -> Cx {
    var r: Cx = x;
    r.re = r.re + 2147483647;
    r.re = r.re + 1;
    return r;
}
fn bar(x: Cx) -> Cx {
    var r: Cx = x;
    r.re = r.re + 1;
    r.re = r.re + 2147483647;
    return r;
}
