// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste8-2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess (-ftrack-macro-expansion=2); macros
// c-note: a(x,y...)=foo(x,##y), b(x,y,z...)=foo(x,##y),
// c-note: c(x,y,z...)=foo(x,##z), d(x)=fo(##x) hand-resolved. The
// c-note: valid expansions a(1)=foo(1), a(1,2,3)=foo(1,2,3),
// c-note: c(1,2)=foo(1,2) and c(1,2,3)=foo(1,2,3) are written out in
// c-note: main (the first macro's empty variadic argument deletes
// c-note: the ## and the comma). b pasting ##y where y is not the
// c-note: variadic parameter, and d(1) at fo(##x), are dg-errors
// c-note: ("valid preprocessing token") with no SafeC form, dropped.
extern "C" {
    fn foo(first: c_int, ...) -> c_int;
}
fn main() -> i32 {
    var r1: c_int = foo(1);
    var r2: c_int = foo(1, 2, 3);
    var r3: c_int = foo(1, 2);
    var r4: c_int = foo(1, 2, 3);
    return 0;
}
