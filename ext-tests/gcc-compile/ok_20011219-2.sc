// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011219-2.c
// tags: portable c89
// c-note: bar is an extern "C" declaration. The conditional
// c-note: expressions become sequenced ifs with temporaries; the
// c-note: divisions are done in c_ulong with explicit casts. Field
// c-note: reads/writes through z are inside unsafe.
struct S_s {
    a: c_ulong,
    b: f64,
    c: f64
}
extern "C" {
    fn bar(a: f64, b: f64) -> f64;
}
fn foo(x: c_ulong, y: c_uint, z: ptr S_s) -> i32 {
    var za: c_ulong = 0;
    var zb: f64 = 0.0;
    unsafe {
        za = (*z).a;
    }
    var a: c_uint = za as c_uint;
    var ydiv: c_ulong = (y as c_ulong) / za;
    var b: i32 = 1;
    if (ydiv > (1 as c_ulong)) {
        b = ydiv as i32;
    }
    var ydivb: c_uint = y / (b as c_uint);
    if ((ydivb as c_ulong) < za) {
        a = ydivb;
    } else {
        a = za as c_uint;
    }
    unsafe {
        zb = (*z).b;
    }
    var prod: f64 = zb * bar(a as f64, x as f64);
    unsafe {
        (*z).c = prod;
    }
    return 0;
}
