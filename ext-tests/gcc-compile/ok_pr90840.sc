// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr90840.c
// tags: portable c99 gcc-ext
// c-note: _Complex long double becomes a struct pair
// c-note: complex_ld (long double maps to f64). The packed
// c-note: attribute on T is dropped (SafeC structs are unpacked);
// c-note: the S/T values are stored through a pointer cast
// c-note: inside unsafe, as in the C source.
struct S {
    a: c_longlong,
    b: i32
}
struct T {
    a: c_longlong,
    b: c_char
}
struct complex_ld {
    re: f64,
    im: f64
}
extern "C" {
    fn foo() -> S;
    fn baz() -> T;
}
fn bar() -> void {
    var c: complex_ld = complex_ld { re: 0.0, im: 0.0 };
    unsafe {
        *((&c) as ptr void as ptr S) = foo();
    }
}
fn qux() -> void {
    var c: complex_ld = complex_ld { re: 0.0, im: 0.0 };
    unsafe {
        *((&c) as ptr void as ptr T) = baz();
    }
}
