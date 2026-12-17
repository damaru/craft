// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/b.c
// tags: portable c89
// c-note: the integer-to-pointer cast and the dereference store are
// c-note: inside unsafe. main falls off the end in C; return 0 added.
fn main() -> i32 {
    unsafe {
        *(25 as ptr c_short) = 123 as c_short;
    }
    return 0;
}
