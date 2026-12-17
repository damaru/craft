// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45728.c
// tags: portable c99
// c-note: union U v = { &i } sets the first member (m); the address of
// c-note: the var global i is taken inside unsafe. The union field
// c-note: reads u.d/v.d are inside unsafe; the bool result is returned
// c-note: as 1/0 like the C int comparison.
union U {
    m: ptr i32,
    d: f64
}
var i: i32 = 0;
var u: U = U { };
fn foo() -> i32 {
    var v: U = U { };
    unsafe {
        v.m = (&i) as ptr i32;
    }
    var eq: bool = false;
    unsafe {
        eq = u.d == v.d;
    }
    if (eq) {
        return 1;
    }
    return 0;
}
