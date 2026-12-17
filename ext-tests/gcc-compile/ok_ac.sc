// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ac.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalized; ~0xffff folds to ~65535 on
// c-note: i32. The (unsigned short) cast goes via c_ushort then i32.
// c-note: printf/puts via cinclude stdio.h.
use io = cinclude("stdio.h");
fn barfoo(a: i32) -> i32 {
    return (a << 16) & (~65535);
}
fn foobar(a: i32) -> i32 {
    return ((a as c_ushort) as i32) << 15;
}
fn foo(a: i32) -> i32 {
    return (a & 289) << 31;
}
fn bar(a: i32) -> i32 {
    return (a & (~65535)) << 16;
}
fn main() -> i32 {
    for (var a: i32 = 1; a != 0; a += a) {
        io.printf("%d", foo(a) as c_int);
    }
    io.puts("");
    return 0;
}
