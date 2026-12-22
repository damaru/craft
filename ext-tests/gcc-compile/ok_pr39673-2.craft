// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39673-2.c
// tags: portable c89
// c-note: f1/f2 have unspecified-argument prototypes in C; they are
// c-note: declared in an extern block with no parameters. The ternary
// c-note: common type is c_ulonglong, so the int arm is converted up.
extern "C" {
    fn f1() -> c_ulonglong;
    fn f2() -> i32;
}
fn store_aff_word(x: i32) -> i32 {
    var v: c_ulonglong = if (x != 0) { f1() } else { f2() as c_ulonglong };
    return v as i32;
}
