// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/uchar-3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile with -funsigned-char -fpreprocessed: plain char is unsigned c_uchar; -fpreprocessed resolved by hand (no macro expansion needed).
fn foo() -> i32 {
    var f: c_uchar = 0x83;
    if (f == ('\x83' as c_uchar)) {
        f = 0;
    }
    return 0;
}
