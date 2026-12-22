// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100416-1.c
// tags: portable c99 needs-libc
// c-note: Struct tag test renamed test_s (test is reserved). tests[] becomes a
// c-note: local array built from u64 consts cast to c_longlong (large literals
// c-note: are rejected in narrower contexts). sizeof(tests)/sizeof(tests[0])
// c-note: resolved to the literal count 5.
struct test_s { val: c_longlong, ret: i32 }
extern "C" {
    fn abort() -> void;
}
fn movegt(x: i32, y: i32, a: c_longlong) -> i32 {
    const th: u64 = 0xf000000000000000;
    var ths: c_longlong = th as c_longlong;
    var ret: i32 = 0;
    var i: i32 = 0;
    while (i < y) {
        if (a >= ths) {
            ret = x;
        } else {
            ret = y;
        }
        i += 1;
    }
    return ret;
}
fn main() -> i32 {
    const t0: u64 = 0xf000000000000000;
    const t1: u64 = 0xefffffffffffffff;
    const t2: u64 = 0xf000000000000001;
    const t4: u64 = 0x8000000000000000;
    var tests: [5]test_s = [test_s { val: t0 as c_longlong, ret: 0 - 1 }, test_s { val: t1 as c_longlong, ret: 1 }, test_s { val: t2 as c_longlong, ret: 0 - 1 }, test_s { val: 0 as c_longlong, ret: 0 - 1 }, test_s { val: t4 as c_longlong, ret: 1 }];
    var i: i32 = 0;
    while (i < 5) {
        if (movegt(0 - 1, 1, tests[i as usize].val) != tests[i as usize].ret) {
            abort();
        }
        i += 1;
    }
    return 0;
}
