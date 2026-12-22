// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021010-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: INT_MAX is 2147483647; the chained int divisions keep the C order.
use libc = cinclude("stdlib.h");
fn sub() -> i32 {
    var dummy: i32 = 0;
    var a: i32 = 16;
    if ((a / 2147483647) / 16 == 0) {
        return 0;
    } else {
        return (a / 2147483647) / 16;
    }
}
fn main() -> i32 {
    if (sub() != 0) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
