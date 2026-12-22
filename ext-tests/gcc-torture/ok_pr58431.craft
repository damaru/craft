// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58431.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the volatile qualifier is dropped, m = i ^= 1 is
// c-note: sequenced, and j = j || c becomes an if expression.
// c-note: __builtin_abort is abort. var global accesses are in
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
}
var a: c_char = 0;
var h: c_char = 0;
var b: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var g: i32 = 0;
var j: i32 = 0;
var k: i32 = 0;
var c: i32 = 0;
var i: c_short = 0;
fn main() -> i32 {
    unsafe {
        i = (i ^ (1 as c_short)) as c_short;
        var m: i32 = i as i32;
        b = 0;
        while (b < 1) {
            var o: c_char = m as c_char;
            g = k;
            j = if ((j != 0) || (c != 0)) { 1 } else { 0 };
            if (a != o) {
                while (d < 1) {
                    d += 1;
                }
            } else {
                var p2: ptr c_char = (&h) as ptr c_char;
                *p2 = 1;
                while (e != 0) {
                    e += 1;
                }
            }
            b += 1;
        }
        if (h != (0 as c_char)) {
            abort();
        }
        return 0;
    }
}
