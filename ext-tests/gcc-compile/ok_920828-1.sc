// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920828-1.c
// tags: portable c89
// c-note: the char array values are spelled as c_char literals. The
// c-note: ternary index is sequenced through idx; the global array
// c-note: read (converted back to i32) is inside unsafe.
var a: [2]c_char = [4, 5];
fn f(n: i32) -> i32 {
    var idx: i32 = 0;
    if (n < 2) {
        idx = n;
    } else {
        idx = 0;
    }
    unsafe {
        return a[idx] as i32;
    }
}
