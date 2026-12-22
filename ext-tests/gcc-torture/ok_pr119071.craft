// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr119071.c
// tags: portable c89 needs-libc
// c-note: var global accesses are sequenced in unsafe blocks; the bool
// c-note: equality test converts to i32 with as.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
fn main() -> i32 {
    var c: i32 = 0;
    var av: i32 = 0;
    unsafe {
        av = ga;
    }
    if ((av + 2) != 0) {
        c = 1;
    }
    var d: i32 = (((1 + c - 2 + c) == 1) as i32) - 1;
    var bv: i32 = (((d + 1) << d) + d);
    var bv2: i32 = 0;
    unsafe {
        gb = bv;
        bv2 = gb;
    }
    if (bv2 != 1) {
        abort();
    }
    return 0;
}
