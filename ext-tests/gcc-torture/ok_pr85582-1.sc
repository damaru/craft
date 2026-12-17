// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85582-1.c
// tags: portable c89
// c-note: goto L1/L2 become while(true) loops with break at the C
// c-note: test; all global accesses are inside one unsafe block.
var ga: i32 = 0;
var gb: i32 = 0;
var gd: i32 = 2;
var ge: i32 = 0;
var gc: c_longlong = 1 as c_longlong;
fn main() -> i32 {
    var g: i32 = 6;
    var i: c_longlong = 0 as c_longlong;
    unsafe {
        while (true) {
            ge = gd;
            if (ga == 0) {
                break;
            }
        }
        g -= 1;
        i = gc >> (~((~ge) | (~g)));
        while (true) {
            gc = ((gb as c_longlong) % gc) * i;
            if (ge != 0) {
                break;
            }
        }
    }
    return 0;
}
