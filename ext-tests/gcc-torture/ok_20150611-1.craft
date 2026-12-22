// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20150611-1.c
// tags: portable c89
// c-note: the whole body is in unsafe because it reads and writes the var
// c-note: globals; b++ is written b = (b + 1) as c_short; the empty inner
// c-note: for(;c;) loop becomes while (c != 0) with an empty body.
var a: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var b: c_short = 0;
fn main() -> i32 {
    unsafe {
        var e: [1]i32 = [0];
        for (; b < (2 as c_short); b = ((b as i32) + 1) as c_short) {
            a = 0;
            if (b == (28378 as c_short)) {
                a = e[b as i32];
            }
            if (!(((d != 0) || (b != 0)))) {
                while (c != 0) {
                }
            }
        }
    }
    return 0;
}
