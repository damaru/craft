// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr66168.c
// tags: portable c89
// c-note: The outer loop counter b is a global, so the loops poll it inside
// c-note: unsafe. The ternary value is sequenced: the 1/f division is only
// c-note: formed when f is nonzero, through a temp.
var a: i32 = 0;
var b: i32 = 0;
fn fn1() -> void {
    while (true) {
        unsafe {
            b = 0;
        }
        while (true) {
            var bv: i32 = 0;
            unsafe {
                bv = b;
            }
            if (!(bv < 3)) {
                break;
            }
            var ebuf: [2]c_char = [0, ..];
            var f: c_char = ebuf[1];
            var val: i32 = 0;
            if (f != (0 as c_char)) {
                val = 1 / (f as i32);
            }
            unsafe {
                a = a ^ val;
            }
            unsafe {
                b = b + 1;
            }
        }
    }
}
