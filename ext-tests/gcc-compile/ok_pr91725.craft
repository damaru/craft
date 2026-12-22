// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr91725.c
// tags: portable c89
// c-note: the shift count converts to the left operand type
// c-note: c_ulonglong (shift counts must match, see the
// c-note: translation notes).
fn foo(x: c_ulonglong, y: c_ulonglong, z: i32) -> c_ulonglong {
    var denom: c_ulonglong = (1 as c_ulonglong) << (z as c_ulonglong);
    return (x + y) / denom;
}
