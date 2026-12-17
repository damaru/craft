// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68249.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GNU omitted-middle ?: is sequenced explicitly (the condition
// c-note: value 0/1 is used when true); logical operators producing
// c-note: int values are materialised as 0/1; j is zero-initialised.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var g: i32 = 0;
var k: i32 = 0;
var l: i32 = 0;
var m: i32 = 0;
var n: i32 = 0;
var h: c_char = 0;
fn fn1() -> void {
    unsafe {
        while (k != 0) {
            var t1: i32 = if (b != 0 || c < 0 || c > 1) { 1 } else { 0 };
            m = if (t1 != 0) { t1 } else { c };
            var c1: i32 = if (((m > 1) as i32) > (1 >> m)) { 1 } else { 0 };
            var c2: i32 = if (n != 0 || m < 0 || c1 != 0) { 1 } else { 0 };
            var rhs: i32 = 1 << m;
            g = if (c2 != 0) { c2 } else { rhs };
            l = g;
            k += 1;
        }
        l = b + 1;
        while (b < 1) {
            h = (a + 1) as c_char;
            b += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        var j: c_char = 0;
        while (a < 1) {
            fn1();
            if (h != 0) {
                j = h;
            }
            if ((j as i32) > c) {
                g = 0;
            }
            a += 1;
        }
        if ((h as i32) != 1) {
            abort();
        }
        return 0;
    }
}
