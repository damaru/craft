// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21562.c
// tags: portable c89 needs-libc
// c-note: the dg -fno-inline line is dropped (no meaning in SafeC).
// c-note: abort/exit come from cinclude stdlib.h. (f.b == b) as the
// c-note: first argument is sequenced through an i32 temporary.
use sl = cinclude("stdlib.h");
struct foo {
    a: i32,
    b: i32,
    c: i32
}
fn brother(a: i32, b: i32, c: i32) -> void {
    if (a != 0) {
        sl.abort();
    }
}
fn sister(f: foo, b: i32, c: i32) -> void {
    var av: i32 = 0;
    if (f.b == b) {
        av = 1;
    }
    brother(av, b, c);
}
fn main() -> i32 {
    var f: foo = foo { a: 7, b: 8, c: 9 };
    sister(f, 1, 2);
    sl.exit(0);
}
