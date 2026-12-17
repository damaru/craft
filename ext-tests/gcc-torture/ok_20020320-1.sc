// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020320-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the four GNU statement expressions are hoisted into sequential
// c-note: local declarations; temp3/temp4 start zero-initialised so only
// c-note: the x field is set as in C.
use libc = cinclude("stdlib.h");
struct Large { x: i32, y: [9]i32 }
fn main() -> i32 {
    var fixed: i32 = 0;
    var temp1: i32 = 2;
    var temp2: i32 = 1;
    fixed = temp1 - temp2;
    if (fixed != 1) {
        libc.abort();
    }
    var temp3: Large = Large { x: 0, y: [0, ..] };
    temp3.x = 2;
    var temp4: Large = Large { x: 0, y: [0, ..] };
    temp4.x = 1;
    fixed = temp3.x - temp4.x;
    if (fixed != 1) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
