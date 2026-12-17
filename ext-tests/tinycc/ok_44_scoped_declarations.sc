// source: refs/tinycc/tests/tests2/44_scoped_declarations.c
// tags: portable c89 needs-libc
// run: it's all good
// c-note: the loop-body local b is kept and tested dead (value unused in C).
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: i32 = 0;
    for (a = 0; a < 2; a += 1) {
        var b: i32 = a;
        if (b < 0) {
            io.printf("never\n");
        }
    }
    io.printf("it's all good\n");
    return 0;
}
