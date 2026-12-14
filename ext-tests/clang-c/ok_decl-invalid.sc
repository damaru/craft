// source: refs/rust/src/llvm-project/clang/test/Sema/decl-invalid.c
// tags: sema
// review: fixed E401 migration: read-only global `test1` became const
// c-note: upstream is -verify and almost every line is an expected error or
// warning: anonymous union typedef without definition, `int r[x()]` with
// void call element type, `static y ?;`, `int;`/`typedef int;`/`const int;`/
// `struct;` declaring nothing, and `register int test1;` at file scope.
// An ok_ file must be well formed, so only the salvageable declarations
// are kept, in shape: typedef union __mbstate_t becomes a named union item
// U_mbstate_t (anonymous union definition required by clang; SafeC unions
// are named). void x(void) is kept as fn x() -> void (called only as an
// int check replaced by i32 0, since array size with void element is the
// error being tested; r becomes [0]i32-equivalent scalar). `static y ?;`
// is dropped as unparseable. `int;` etc. are dropped (they declare
// nothing). typedef int I is kept as type I = i32 and I; dropped.
// `register int test1;` at file scope becomes plain `const test1: i32 = 0;`
// (illegal storage class error dropped). Main added for run mode (no C
// main); it exercises the void fn and the kept globals.
union U_mbstate_t {
    dummy: i32,
}

type I = i32;

fn x() -> void {
}

const test1: i32 = 0;

fn main() -> i32 {
    x();
    var r: i32 = 0;
    if (r != 0) { return 1; }
    if (test1 != 0) { return 2; }
    var iv: I = 3;
    if (iv != 3) { return 3; }
    return 0;
}
