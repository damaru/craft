// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090518-1.c
// tags: portable c89
// c-note: *(float *)&j is sequenced through a ptr f32 to j, read inside
// c-note: unsafe. i == 42 becomes 1 or 0 via an if expression.
fn foo(i: i32) -> f32 {
    var j: i32 = if (i == 42) { 1 } else { 0 };
    var p: ptr f32 = null;
    unsafe {
        p = (&j) as ptr f32;
        return *p;
    }
}
