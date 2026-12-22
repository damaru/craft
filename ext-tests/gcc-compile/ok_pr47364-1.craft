// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47364-1.c
// tags: portable c89
// c-note: writes to the file-scope var array foo are inside unsafe.
var foo: [256]c_uchar = [0, ..];
fn arc4_init() -> void {
    var n: i32 = 0;
    for (n = 0; n < 256; n += 1) {
        unsafe {
            foo[n as usize] = n as c_uchar;
        }
    }
}
