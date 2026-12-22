// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030316-1.c
// tags: portable c89 needs-libc
// c-note: the C cast to unsigned int makes the comparison non-negative, so
// c-note: it is written as an unsigned comparison against 0; explicit
// c-note: conversions replace C's usual arithmetic conversions.
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var j: c_long = 0x40000000;
    if ((((0x40000000 as c_long) + j) as c_uint) < (0 as c_uint)) {
        abort();
    }
    return 0;
}
