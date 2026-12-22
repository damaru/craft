// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/s.c
// tags: portable c89
// c-note: K&R parameters in declaration order s1, i1, i2, s2;
// c-note: s2 is a var parameter because the C body assigns its
// c-note: fields.
struct foo { a: i32, b: i32, c: i32, d: i32, doubl: f64 }
var s1: foo = foo { a: 0, b: 0, c: 0, d: 0, doubl: 0.0 };
var s2: foo = foo { a: 0, b: 0, c: 0, d: 0, doubl: 0.0 };
fn structret(s1: foo, i1: i32, i2: i32, var s2: foo) -> foo {
    if (i1 != i2) {
        if (i1 < i2) {
            return s1;
        } else {
            return s2;
        }
    }
    s2.a = 11;
    s2.b = 22;
    s2.c = s1.c;
    s2.d = s1.d;
    return s2;
}
