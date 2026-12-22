// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040914-1.c
// tags: portable c89
// c-note: t/u are var globals: every read/write sequenced inside
// c-note: unsafe. k = i++ sequenced (assign, then increment).
// c-note: result kept as in C (unused). The inner while(!j) spin on
// c-note: global t re-reads t into a temp each turn.
extern "C" {
    fn clobber_k(k: ptr i32) -> i32;
    fn barrier() -> i32;
}
var t: i32 = 0;
var u: i32 = 0;
fn process_second_stream() -> i32 {
    var k: i32 = 0;
    var i: i32 = 0;
    var j: i32 = 0;
    var result: i32 = 0;
    clobber_k((&k) as ptr i32);
    var tv: i32 = 0;
    unsafe {
        tv = t;
    }
    while (tv != 0) {
        unsafe {
            tv = t;
        }
    }
    while (j == 0) {
        while (j == 0) {
            barrier();
            var tv2: i32 = 0;
            unsafe {
                tv2 = t;
            }
            if (tv2 == 0) {
                break;
            } else if (tv2 == 1) {
                unsafe {
                    t = 2;
                }
            } else {
                if (tv2 < 0) {
                    j = 1;
                }
                var uv: i32 = 0;
                unsafe {
                    uv = u;
                }
                if (uv < 0) {
                    k = i;
                    i += 1;
                }
            }
        }
        var uv2: i32 = 0;
        unsafe {
            uv2 = u;
        }
        if ((j == 0) && (uv2 != 0)) {
            j = 1;
        }
    }
    return 0;
}
