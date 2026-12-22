// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020716-1.c
// tags: portable c89 needs-libc
// c-note: the nested blocks and goto lab1 just fall through, so the
// c-note: locals t1/t2 are hoisted and the goto/label removed; bool flag1
// c-note: is kept as i32 0/1 as in C.
use libc = cinclude("stdlib.h");
fn sub1(val: i32) -> i32 {
    return val;
}
fn testcond(val: i32) -> i32 {
    var flag1: i32 = 0;
    var t1: i32 = val;
    var t2: i32 = t1;
    flag1 = (sub1(t2) == 0) as i32;
    if (flag1 != 0) {
        return 0x4d0000;
    } else {
        return 0;
    }
}
fn main() -> i32 {
    if (testcond(1) != 0) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
