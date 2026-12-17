// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020309-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested sub2 (never called; it would assign i = 2 and
// c-note: step p) is dropped - SafeC has no nested functions. sub1
// c-note: falls off the end in C; it returns the read j cast to i32.
// The p[i] read is inside unsafe.
fn sub1(p: ptr c_char, i: i32) -> i32 {
    var j: c_char = 0;
    unsafe {
        j = p[i as usize];
    }
    return j as i32;
}
