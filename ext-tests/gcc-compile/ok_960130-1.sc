// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960130-1.c
// tags: portable c89
// c-note: the inner-scope extern int a[] declaration is the file-scope
// c-note: definition; *a is read as a[0] inside unsafe.
var a: [1]i32 = [0];
fn main() -> i32 {
    var v: i32 = 0;
    unsafe {
        v = a[0];
    }
    return v;
}
