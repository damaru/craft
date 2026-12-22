// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20140326-1.c
// tags: portable c89
// c-note: reading the var global a is inside unsafe.
var a: i32 = 0;
fn main() -> i32 {
    var e: [2]c_char = [0, 0];
    var f: c_char = 0;
    unsafe {
        if (a == 131072) {
            f = e[a];
        }
    }
    return f as i32;
}
