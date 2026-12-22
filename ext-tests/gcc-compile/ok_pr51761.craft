// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51761.c
// tags: portable c99 gcc-ext
// c-note: the GNU statement expression ({ struct S a = x; foo(a); })
// c-note: is sequenced as a local plus the return call. foo has
// c-note: only a prototype in C, so it is an extern "C" declaration.
struct S {
    len: c_uint
}
extern "C" {
    fn foo(v: S) -> S;
}
fn bar(x: S) -> S {
    var a: S = x;
    return foo(a);
}
