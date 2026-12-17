// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930611-1.c
// tags: portable c89
// c-note: the anonymous local union is named and moved to file scope;
// c-note: the union field write and read are inside unsafe.
union fl_u {
    f: f32,
    l: i32
}
fn f(a1: f32) -> f32 {
    var fl1: fl_u = fl_u { f: 0.0 };
    var lv: i32 = 0;
    unsafe {
        fl1.f = a1;
        lv = fl1.l;
    }
    if (lv != 0) {
        return (1.0 as f32);
    }
    return a1;
}
