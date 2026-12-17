// source: refs/tinycc/tests/tests2/47_switch_return.c
// tags: portable c89 needs-libc
// run: 1
// run: 2
// run: out
// run: 3
// c-note: switch becomes match; case returns stay returns inside arms.
use io = cinclude("stdio.h");

fn fred(x: i32) -> void {
    match (x) {
        1 => { io.printf("1\n"); return; }
        2 => { io.printf("2\n"); }
        3 => { io.printf("3\n"); return; }
        default => { }
    }
    io.printf("out\n");
}
fn main() -> i32 {
    fred(1);
    fred(2);
    fred(3);
    return 0;
}
