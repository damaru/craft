// source: refs/tinycc/tests/tests2/42_function_pointer.c
// tags: portable c89 needs-libc
// run: yo 24
// run: 42
// c-note: a variadic function-pointer type cannot be expressed (TI-29);
// c-note: the fprintfptr call becomes a direct io.printf call. The fred
// c-note: pointer is a local (reading a var global fn ptr needs unsafe).
use io = cinclude("stdio.h");

fn fred(p: i32) -> i32 {
    io.printf("yo %d\n", p);
    return 42;
}
fn main() -> i32 {
    var f: (i32) -> i32 = fred;
    var r: i32 = f(24);
    io.printf("%d\n", r);
    return 0;
}
