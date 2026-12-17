// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040303-2.c
// tags: portable c89 needs-libc
// c-note: _Bool temps kept as bool. The goto endfirstif has a plain
// c-note: structured equivalent (if/else assigning iftemp1), used
// c-note: here. init_xy/abort declared; x read inside unsafe.
use std = cinclude("stdlib.h");
extern "C" {
    fn init_xy() -> void;
}
var x: i32 = 0;
var y: i32 = 0;
fn test4() -> void {
    var x1: i32 = 0;
    init_xy();
    unsafe {
        x1 = x;
    }
    x1 += 1;
    var iftemp1: bool = false;
    if (x1 != 3) {
        iftemp1 = true;
    } else {
        iftemp1 = false;
    }
    var iftemp0: bool = iftemp1;
    if (iftemp0) {
        std.abort();
    }
}
