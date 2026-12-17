// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr56745.c
// tags: portable c89
// c-note: the pre-increments ++a[i] are sequenced explicitly
// c-note: (increment, then test or fall through) inside unsafe
// c-note: on the global array.
var a: [6]c_uchar = [0, ..];
fn foo() -> void {
    for (var i: i32 = 5; i >= 0; i -= 1) {
        var v: c_uchar = 0;
        unsafe {
            a[i as usize] += 1;
            v = a[i as usize];
        }
        if (v != (0 as c_uchar)) {
            break;
        }
        unsafe {
            a[i as usize] += 1;
        }
    }
}
