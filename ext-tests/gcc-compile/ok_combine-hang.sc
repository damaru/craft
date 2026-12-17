// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/combine-hang.c
// tags: portable c89
// c-note: the anonymous struct inside the union becomes the named
// c-note: struct ieee_parts; long becomes c_long. Union field writes
// c-note: and reads are inside unsafe. Uninitialised locals are
// c-note: zero-initialised.
struct ieee_parts {
    msw: c_ulong,
    lsw: c_ulong
}
union ieee_double_shape_type {
    value: f64,
    parts: ieee_parts
}
fn f(iy: i32) -> f64 {
    var z: f64 = 0.0;
    var t: f64 = 0.0;
    var u: ieee_double_shape_type = ieee_double_shape_type { };
    var v: ieee_double_shape_type = ieee_double_shape_type { };
    if (iy == 1) {
        return 0.0;
    }
    unsafe {
        u.parts.msw = iy as c_ulong;
        u.parts.lsw = 0;
        z = u.value;
        v.parts.msw = iy as c_ulong;
        v.parts.lsw = 0;
        t = v.value;
    }
    return 1.0 + z + t + t;
}
