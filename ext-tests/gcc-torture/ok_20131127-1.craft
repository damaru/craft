// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20131127-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: #pragma pack(1) dropped: no sizeof/layout assertion observes the
// c-note: packing; struct copies carry the same values. Globals renamed ga..ge
// c-note: and accessed in unsafe.
struct S0 { f0: i32, f1: i32, f2: i32, f3: c_short }
var ga: c_short = 1 as c_short;
var gb: S0 = S0 { f0: 1, f1: 0, f2: 0, f3: 0 as c_short };
var gc: S0 = S0 { f0: 0, f1: 0, f2: 0, f3: 0 as c_short };
var gd: S0 = S0 { f0: 0, f1: 0, f2: 0, f3: 0 as c_short };
var ge: S0 = S0 { f0: 0, f1: 0, f2: 0, f3: 0 as c_short };
extern "C" {
    fn abort() -> void;
}
fn fn1() -> S0 {
    unsafe {
        return gc;
    }
}
fn fn2() -> void {
    unsafe {
        gb = fn1();
        ga = 0 as c_short;
        gd = ge;
    }
    return;
}
fn main() -> i32 {
    fn2();
    unsafe {
        if (ga != 0 as c_short) {
            abort();
        }
    }
    return 0;
}
