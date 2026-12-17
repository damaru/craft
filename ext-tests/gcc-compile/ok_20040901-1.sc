// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040901-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((__mode__(__QI__))) dropped (the char-sized
// c-note: enum representation is not observable in this declaration-
// c-note: only test); enum members stay unqualified in the definition
// c-note: and qualified at the use.
enum x {
    a,
    b
}
var foo: x = x.a;
