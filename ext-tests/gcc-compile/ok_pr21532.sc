// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21532.c
// tags: portable c89
// c-note: sizeof(unsigned long) + 2 is spelled as a function-local
// c-note: const array length. The for loop is sequenced as a while
// c-note: with b decremented at the tail; buf_[b] is indexed through
// c-note: the pointer inside unsafe.
extern "C" {
    fn foo(a: i32) -> i32;
}
fn bar(key: c_uchar) -> i32 {
    const n: usize = sizeof(c_ulong) + (2 as usize);
    var buf: [n]c_uchar = [0, ..];
    var b: c_uchar = 0;
    var buf_: ptr c_uchar = (&buf[1]) as ptr c_uchar;
    b = 8 as c_uchar;
    while (b != (0 as c_uchar)) {
        unsafe {
            buf_[b as usize] = key >> b;
        }
        b = (b - (1 as c_uchar)) as c_uchar;
    }
    return foo(b as i32);
}
