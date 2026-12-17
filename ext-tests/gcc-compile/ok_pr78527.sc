// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78527.c
// tags: portable c89
// c-note: unsigned and short globals map to c_uint and c_short. The
// c-note: shift count is cast to c_uint to match the shifted operand
// c-note: type. -(a >> f) is widened through i32 and narrowed to
// c_short on assignment to e. The missing return at the end of main
// c-note: is left as falling off the end (the loop is infinite).
// c-note: All globals are accessed inside unsafe.
var a: c_uint = 0 as c_uint;
var b: c_short = 0;
var e: c_short = 0;
var c: ptr i32 = null;
var d: c_char = 0;
fn main() -> i32 {
    unsafe {
        var f: i32 = 80;
        while (true) {
            if (f > 432) {
                *c = (a as i32);
            }
            while (b != (0 as c_short)) {
                if (d != (0 as c_char)) {
                    e = (((0 - ((a >> (f as c_uint)) as i32))) as c_short);
                }
            }
            c = ((&f) as ptr i32);
            b = e;
        }
    }
}
