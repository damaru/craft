// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991026-1.c
// tags: portable c89
// c-note: the anonymous union gets a name; union field read/write are
// c-note: inside unsafe; foo falls off the end in C so a return 0 is
// c-note: added. something_f is an extern "C" declaration.
union anon_u { f: f32, d: f64 }
extern "C" {
    fn something_f(x: f32) -> void;
}
fn foo() -> i32 {
    var u: anon_u = anon_u { f: 0.0 };
    var pu: ptr anon_u = (&u) as ptr anon_u;
    unsafe {
        u.f = 1.0;
    }
    var fv: f32 = 0.0;
    unsafe {
        fv = u.f;
    }
    something_f(fv);
    return 0;
}
