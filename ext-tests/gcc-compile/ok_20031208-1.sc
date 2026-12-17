// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031208-1.c
// tags: portable c89
// c-note: long double has no SafeC spelling and maps to f64; the
// c-note: literal 1.2345E6 is folded to 1234500.0.
extern "C" {
    fn foo(a: i32, ...) -> i32;
}
fn bar() -> i32 {
    var l: f64 = 1234500.0;
    foo(0, l);
    return 0;
}
