// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr35163.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the #if(__SIZEOF_INT__ >= 4) branch is taken (int is at
// c-note: least 4 bytes here), so the comparison is a > (unsigned
// c-note: short)b with both sides promoted to i32 through explicit
// c-note: casts.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: c_schar = -30 as c_schar;
    var b: c_schar = -31 as c_schar;
    var av: i32 = a as i32;
    var bv: i32 = (b as c_ushort) as i32;
    if (av > bv) {
        abort();
    }
    return 0;
}
