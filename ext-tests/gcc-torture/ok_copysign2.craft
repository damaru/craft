// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/copysign2.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the TEST macro is expanded by hand for float, double and long
// c-note: double (mapped to f64). __builtin_copysign copies the sign bit
// c-note: through a union; __builtin_inf/__builtin_nan become canonical
// c-note: inf and quiet NaN bit patterns through a union. The memcmp byte
// c-note: comparison becomes equality of the union bit patterns
// c-note: (eqbits_f/eqbits_d). The static Y/Z tables become local arrays
// c-note: in each test fn. C test is renamed test_d (test is reserved).
union FB { u: u32, f: f32 }
union DB { u: u64, d: f64 }
extern "C" {
    fn abort() -> void;
}
fn inf_f() -> f32 {
    var b: FB = FB { u: (127 as u32) * (16777216 as u32), f: 0.0 as f32 };
    unsafe {
        return b.f;
    }
}
fn nan_f() -> f32 {
    var b: FB = FB { u: (32704 as u32) * (65536 as u32), f: 0.0 as f32 };
    unsafe {
        return b.f;
    }
}
fn inf_d() -> f64 {
    var b: DB = DB { u: (2047 as u64) << (52 as u64), d: 0.0 };
    unsafe {
        return b.d;
    }
}
fn nan_d() -> f64 {
    var b: DB = DB { u: (32760 as u64) << (48 as u64), d: 0.0 };
    unsafe {
        return b.d;
    }
}
fn copysign_f(x: f32, y: f32) -> f32 {
    var b: FB = FB { u: 0 as u32, f: 0.0 as f32 };
    var by: FB = FB { u: 0 as u32, f: 0.0 as f32 };
    unsafe {
        b.f = x;
        by.f = y;
        var mask: u32 = (0 as u32 - 1 as u32) >> (1 as u32);
        var signb: u32 = (0 as u32 - 1 as u32) - mask;
        b.u = (b.u & mask) | (by.u & signb);
        return b.f;
    }
}
fn copysign_d(x: f64, y: f64) -> f64 {
    var b: DB = DB { u: 0 as u64, d: 0.0 };
    var by: DB = DB { u: 0 as u64, d: 0.0 };
    unsafe {
        b.d = x;
        by.d = y;
        var mask: u64 = (0 as u64 - 1 as u64) >> (1 as u64);
        var signb: u64 = (0 as u64 - 1 as u64) - mask;
        b.u = (b.u & mask) | (by.u & signb);
        return b.d;
    }
}
fn eqbits_f(a: f32, b: f32) -> bool {
    var x: FB = FB { u: 0 as u32, f: 0.0 as f32 };
    var y: FB = FB { u: 0 as u32, f: 0.0 as f32 };
    unsafe {
        x.f = a;
        y.f = b;
        return x.u == y.u;
    }
}
fn eqbits_d(a: f64, b: f64) -> bool {
    var x: DB = DB { u: 0 as u64, d: 0.0 };
    var y: DB = DB { u: 0 as u64, d: 0.0 };
    unsafe {
        x.d = a;
        y.d = b;
        return x.u == y.u;
    }
}
fn test_f() -> void {
    var yv: [8]f32 = [2.0 as f32, -2.0 as f32, -2.0 as f32, -2.0 as f32, -2.0 as f32, 2.0 as f32, -0.0 as f32, inf_f()];
    var zv: [8]f32 = [1.0 as f32, -1.0 as f32, -1.0 as f32, -0.0 as f32, -0.0 as f32, 0.0 as f32, 0.0 as f32 - inf_f(), nan_f()];
    var r: [8]f32 = [0.0 as f32, ..];
    r[0] = copysign_f(1.0 as f32, yv[0]);
    r[1] = copysign_f(1.0 as f32, yv[1]);
    r[2] = copysign_f(-1.0 as f32, yv[2]);
    r[3] = copysign_f(0.0 as f32, yv[3]);
    r[4] = copysign_f(-0.0 as f32, yv[4]);
    r[5] = copysign_f(-0.0 as f32, yv[5]);
    r[6] = copysign_f(inf_f(), yv[6]);
    r[7] = copysign_f(0.0 as f32 - nan_f(), yv[7]);
    for (var i: i32 = 0; i < 8; i += 1) {
        if (!eqbits_f(r[i], zv[i])) { abort(); }
    }
}
fn test_d() -> void {
    var yv: [8]f64 = [2.0, -2.0, -2.0, -2.0, -2.0, 2.0, -0.0, inf_d()];
    var zv: [8]f64 = [1.0, -1.0, -1.0, -0.0, -0.0, 0.0, 0.0 - inf_d(), nan_d()];
    var r: [8]f64 = [0.0, ..];
    r[0] = copysign_d(1.0, yv[0]);
    r[1] = copysign_d(1.0, yv[1]);
    r[2] = copysign_d(-1.0, yv[2]);
    r[3] = copysign_d(0.0, yv[3]);
    r[4] = copysign_d(-0.0, yv[4]);
    r[5] = copysign_d(-0.0, yv[5]);
    r[6] = copysign_d(inf_d(), yv[6]);
    r[7] = copysign_d(0.0 - nan_d(), yv[7]);
    for (var i: i32 = 0; i < 8; i += 1) {
        if (!eqbits_d(r[i], zv[i])) { abort(); }
    }
}
fn test_l() -> void {
    var yv: [8]f64 = [2.0, -2.0, -2.0, -2.0, -2.0, 2.0, -0.0, inf_d()];
    var zv: [8]f64 = [1.0, -1.0, -1.0, -0.0, -0.0, 0.0, 0.0 - inf_d(), nan_d()];
    var r: [8]f64 = [0.0, ..];
    r[0] = copysign_d(1.0, yv[0]);
    r[1] = copysign_d(1.0, yv[1]);
    r[2] = copysign_d(-1.0, yv[2]);
    r[3] = copysign_d(0.0, yv[3]);
    r[4] = copysign_d(-0.0, yv[4]);
    r[5] = copysign_d(-0.0, yv[5]);
    r[6] = copysign_d(inf_d(), yv[6]);
    r[7] = copysign_d(0.0 - nan_d(), yv[7]);
    for (var i: i32 = 0; i < 8; i += 1) {
        if (!eqbits_d(r[i], zv[i])) { abort(); }
    }
}
fn main() -> i32 {
    test_f();
    test_d();
    test_l();
    return 0;
}
