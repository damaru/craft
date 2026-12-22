// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68321.c
// tags: portable c89 needs-libc
// c-note: uninitialised locals g and c are zero-initialised; the
// c-note: expression statement u || n is sequenced into a dummy local.
extern "C" {
    fn abort() -> void;
}
var e: i32 = 1;
var u: i32 = 5;
var t2: i32 = 0;
var t5: i32 = 0;
var i: i32 = 0;
var k: i32 = 0;
var a: [1]i32 = [0, ..];
var b: i32 = 0;
var m: i32 = 0;
var n: c_char = 0;
var t: c_char = 0;
fn fn1(p1: i32) -> i32 {
    unsafe {
        var g: [1]i32 = [0, ..];
        while (true) {
            if ((p1 / 3) != 0) {
                while (t5 != 0) {
                    var dummy: i32 = if (u != 0 || (n as i32) != 0) { 1 } else { 0 };
                }
            }
            t2 = p1 & 4;
            if ((b + 1) != 0) {
                return 0;
            }
            u = g[0];
        }
    }
}
fn main() -> i32 {
    unsafe {
        while (e >= 0) {
            var c1: c_char = 0;
            if (m == 0) {
                c1 = t;
            }
            fn1(c1 as i32);
            e -= 1;
        }
        if (a[(t2 as usize)] != 0) {
            abort();
        }
        return 0;
    }
}
