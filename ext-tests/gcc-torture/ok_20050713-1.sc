// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050713-1.c
// tags: portable c89 needs-libc
// c-note: structs are passed by value as in C; the locals are named
// c-note: aval/bval/cval and the results of the void-like check calls
// c-note: are consumed by _r1-_r3 (their values are always 0).
extern "C" {
    fn abort() -> void;
}
struct S { a: i32, b: i32, c: i32 }
fn foo2(x: S, y: S) -> i32 {
    if (x.a != 3 || x.b != 4 || x.c != 5) {
        abort();
    }
    if (y.a != 6 || y.b != 7 || y.c != 8) {
        abort();
    }
    return 0;
}
fn foo3(x: S, y: S, z: S) -> i32 {
    var _r: i32 = foo2(x, y);
    if (z.a != 9 || z.b != 10 || z.c != 11) {
        abort();
    }
    return 0;
}
fn bar2(x: S, y: S) -> i32 {
    return foo2(y, x);
}
fn bar3(x: S, y: S, z: S) -> i32 {
    return foo3(y, x, z);
}
fn baz3(x: S, y: S, z: S) -> i32 {
    return foo3(y, z, x);
}
fn main() -> i32 {
    var aval: S = S { a: 3, b: 4, c: 5 };
    var bval: S = S { a: 6, b: 7, c: 8 };
    var cval: S = S { a: 9, b: 10, c: 11 };
    var _r1: i32 = bar2(bval, aval);
    var _r2: i32 = bar3(bval, aval, cval);
    var _r3: i32 = baz3(cval, aval, bval);
    return 0;
}
