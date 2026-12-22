// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020920-1.c
// tags: portable c89 needs-libc
// c-note: struct types A/B keep their field layout; initialisers nested.
use libc = cinclude("stdlib.h");
struct B { x: i32, y: i32 }
struct A { z: i32, b: B }
fn f() -> A {
    var b: B = B { x: 0, y: 1 };
    var a: A = A { z: 2, b: b };
    return a;
}
fn main() -> i32 {
    var a: A = f();
    if (a.z != 2 || a.b.x != 0 || a.b.y != 1) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
