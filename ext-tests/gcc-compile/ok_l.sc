// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/l.c
// tags: portable c89
// c-note: C's single-parameter main(a) is spelled with the standard
// c-note: argc/argv SafeC main form; the C parameter is argc.
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    return -256 + argc;
}
