// source: refs/c-testsuite/tests/single-exec/00141.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: CAT(foo,bar) and XCAT(FOO,BAR) both paste to foobar, so each
// assignment is foobar = foo + bar
fn main() -> i32 {
    var foo: i32 = 0;
    var bar: i32 = 0;
    var foobar: i32 = 0;
    foobar = foo + bar;
    foobar = foo + bar;
    return 0;
}