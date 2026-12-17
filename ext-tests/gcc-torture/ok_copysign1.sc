// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/copysign1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the TEST macro is expanded by hand for float, double and long
// c-note: double (mapped to f64). __builtin_copysign copies the sign bit
// c-note: through a union; __builtin_inf/__builtin_nan become canonical
// c-note: inf and quiet NaN bit patterns through a union. The memcmp byte
// c-note: comparison of results becomes equality of the union bit patterns
// c-note: (eqbits_f/eqbits_d). The static tables become local arrays in
// c-note: each test fn. C test is renamed test_d (test is reserved).
union FB { u: u32, f: f32 }
union DB { u: u64, d: f64 }
struct Df { x: f32, y: f32, z: f32 }
struct Dd { x: f64, y: f64, z: f64 }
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
    var t: [8]Df = [Df { x: 1.0 as f32, y: 2.0 as f32, z: 1.0 as f32 }, Df { x: 1.0 as f32, y: -2.0 as f32, z: -1.0 as f32 }, Df { x: -1.0 as f32, y: -2.0 as f32, z: -1.0 as f32 }, Df { x: 0.0 as f32, y: -2.0 as f32, z: -0.0 as f32 }, Df { x: -0.0 as f32, y: -2.0 as f32, z: -0.0 as f32 }, Df { x: -0.0 as f32, y: 2.0 as f32, z: 0.0 as f32 }, Df { x: inf_f(), y: -0.0 as f32, z: 0.0 as f32 - inf_f() }, Df { x: 0.0 as f32 - nan_f(), y: inf_f(), z: nan_f() }];
    for (var i: i32 = 0; i < 8; i += 1) {
        var r: f32 = copysign_f(t[i].x, t[i].y);
        if (!eqbits_f(r, t[i].z)) { abort(); }
    }
}
fn test_d() -> void {
    var t: [8]Dd = [Dd { x: 1.0, y: 2.0, z: 1.0 }, Dd { x: 1.0, y: -2.0, z: -1.0 }, Dd { x: -1.0, y: -2.0, z: -1.0 }, Dd { x: 0.0, y: -2.0, z: -0.0 }, Dd { x: -0.0, y: -2.0, z: -0.0 }, Dd { x: -0.0, y: 2.0, z: 0.0 }, Dd { x: inf_d(), y: -0.0, z: 0.0 - inf_d() }, Dd { x: 0.0 - nan_d(), y: inf_d(), z: nan_d() }];
    for (var i: i32 = 0; i < 8; i += 1) {
        var r: f64 = copysign_d(t[i].x, t[i].y);
        if (!eqbits_d(r, t[i].z)) { abort(); }
    }
}
fn test_l() -> void {
    var t: [8]Dd = [Dd { x: 1.0, y: 2.0, z: 1.0 }, Dd { x: 1.0, y: -2.0, z: -1.0 }, Dd { x: -1.0, y: -2.0, z: -1.0 }, Dd { x: 0.0, y: -2.0, z: -0.0 }, Dd { x: -0.0, y: -2.0, z: -0.0 }, Dd { x: -0.0, y: 2.0, z: 0.0 }, Dd { x: inf_d(), y: -0.0, z: 0.0 - inf_d() }, Dd { x: 0.0 - nan_d(), y: inf_d(), z: nan_d() }];
    for (var i: i32 = 0; i < 8; i += 1) {
        var r: f64 = copysign_d(t[i].x, t[i].y);
        if (!eqbits_d(r, t[i].z)) { abort(); }
    }
}
fn main() -> i32 {
    test_f();
    test_d();
    test_l();
    return 0;
}
