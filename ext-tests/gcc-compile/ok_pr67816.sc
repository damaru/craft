// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr67816.c
// tags: portable c89
// c-note: Global a, b, c, d and e are read and written inside unsafe temp
// c-note: blocks. The outer while(e) empty loop is spelled with a poll and
// c-note: break.
var a: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var b: [10]i32 = [0, ..];
fn fn1() -> void {
    var i: i32 = 0;
    var f: i32 = 0;
    while (true) {
        i = 0;
        while (true) {
            var av: i32 = 0;
            unsafe {
                av = a;
            }
            if (!(i < av)) {
                break;
            }
            var cv: i32 = 0;
            var bv: i32 = 0;
            unsafe {
                cv = c;
                bv = b[i as usize];
            }
            if (cv != 0) {
                if (bv != 0) {
                    f = 1;
                }
            } else if (bv != 0) {
                f = 0;
            }
            i = i + 1;
        }
        if (f != 0) {
            unsafe {
                d = d + 1;
            }
        }
        while (true) {
            var ev: i32 = 0;
            unsafe {
                ev = e;
            }
            if (ev == 0) {
                break;
            }
        }
    }
}
