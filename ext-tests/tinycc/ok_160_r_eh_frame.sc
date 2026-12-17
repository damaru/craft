// source: refs/tinycc/tests/tests2/160_r_eh_frame.c
// tags: portable c89 needs-libc
// run: OK
// c-note: f is defined in a companion translation unit in C; an
// c-note: extern decl stands for it here.
use io = cinclude("stdio.h");
extern "C" {
    fn f(x: i32) -> i32;
}
fn main() -> i32 {
    if (f(1) != 2) {
        return 1;
    }
    io.printf("OK\n");
    return 0;
}
