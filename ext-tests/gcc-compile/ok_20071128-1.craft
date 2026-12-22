// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071128-1.c
// tags: portable c89
// c-note: the 1-bit field u is widened to a plain c_uint field: it is
// c-note: only read in t.u = t.u and as a predicate in y || t.u, so no
// c-note: bit-field layout is observed. y || t.u becomes a bool
// c-note: expression cast to c_uint for the unsigned field.
struct S {
    s: c_uint
}
struct T {
    t: [2]S,
    u: c_uint
}
fn foo(x: i32, y: i32, z: i32) -> void {
    var t: T = T { t: [S { s: 0 }, S { s: 0 }], u: 0 };
    t.u = t.u;
    for (var i: i32 = 0; i < x; i += 1) {
        if (z != 1) {
            t.t[i as usize].s = ((y != 0) || (t.u != (0 as c_uint))) as c_uint;
        }
    }
}
