// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-ivopts-2.c
// tags: portable c89 needs-libc
// c-note: the unsigned int * parameter is copied to a local and read
// c-note: inside unsafe; the two boolean operands of the C expected
// c-note: value (7 + (..) + (..)) are sequenced as explicit +1 steps
// c-note: on a c_uint accumulator; the three filling loops share one
// c-note: counter variable.
extern "C" {
    fn abort() -> void;
}
fn check(l: ptr c_uint) -> void {
    var lp: ptr c_uint = l;
    for (var i: i32 = 0; i < 288; i += 1) {
        var expected: c_uint = 7 as c_uint;
        if (i < 256 || i >= 280) {
            expected += 1;
        }
        if (i >= 144 && i < 256) {
            expected += 1;
        }
        var lv: c_uint = 0 as c_uint;
        unsafe {
            lv = lp[i];
        }
        if (lv != expected) {
            abort();
        }
    }
}
fn main() -> i32 {
    var l: [288]c_uint = [0, ..];
    var i: i32 = 0;
    while (i < 144) {
        l[i] = 8 as c_uint;
        i += 1;
    }
    while (i < 256) {
        l[i] = 9 as c_uint;
        i += 1;
    }
    while (i < 280) {
        l[i] = 7 as c_uint;
        i += 1;
    }
    while (i < 288) {
        l[i] = 8 as c_uint;
        i += 1;
    }
    var lp: ptr c_uint = null;
    unsafe {
        lp = (&l[0]) as ptr c_uint;
    }
    check(lp);
    return 0;
}
