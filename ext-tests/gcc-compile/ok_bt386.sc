// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bt386.c
// tags: portable c89 needs-libc
// c-note: implicit-int K&R definitions become typed i32 functions;
// c-note: bar assigns to its first parameter, so it is a var
// c-note: parameter, and its ^= is written as an assignment. foo
// c-note: returns 1/0 for the boolean result. The constant
// c-note: 0x8000000f exceeds the i32 literal cap (E313), so it is
// c-note: built in a u32 local and cast to i32. printf/puts come
// c-note: from cinclude stdio.h. main falls off the end; return 0
// c-note: added.
use io = cinclude("stdio.h");
fn foo(a: i32, b: i32) -> i32 {
    if ((a & (1 << b)) != 0) {
        return 1;
    }
    return 0;
}
fn bar(var a: i32, b: i32) -> i32 {
    a = a ^ (1 << b);
    if (a != 0) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var mv: u32 = 2147483663;
    var m: i32 = mv as i32;
    for (var i: i32 = 0; i < 32; i += 1) {
        io.printf("%d ", foo(m, i));
    }
    io.puts("");
    return 0;
}
