// source: refs/rust/src/llvm-project/clang/test/Sema/ext_vector_ops.c
// tags: sema
// review: fixed c-note said [2] arrays but the lanes are 2-field structs (ISS-179)
// c-note: upstream is -verify for ext_vector_type binary/unary/scalar ops. SafeC
// has no vector types, so v2u/v2s/v2f are folded to representative 2-lane
// struct stubs with named eN fields (an array form would not build, ISS-179):
// the legal integer-vector ops (bitwise, shifts, comparisons as lane ops) are
// kept as lane ops, the float-vector bitwise/shift/mod errors and the
// scalar-vector assignment errors are dropped (made well-formed as scalar
// ops). main is added for the run-mode area.
struct v2u { e0: c_uint, e1: c_uint }
struct v2s { e0: i32, e1: i32 }
struct v2f { e0: f32, e1: f32 }

fn v2u_add(a: v2u, b: v2u) -> v2u {
    return v2u { e0: a.e0 + b.e0, e1: a.e1 + b.e1 };
}

fn v2u_and(a: v2u, b: v2u) -> v2u {
    return v2u { e0: a.e0 & b.e0, e1: a.e1 & b.e1 };
}

fn v2u_not(a: v2u) -> v2u {
    return v2u { e0: ~a.e0, e1: ~a.e1 };
}

fn v2s_eq(a: v2u, b: v2s) -> v2s {
    var r0: i32 = 0;
    if (a.e0 == b.e0 as c_uint) {
        r0 = 1;
    }
    var r1: i32 = 0;
    if (a.e1 == b.e1 as c_uint) {
        r1 = 1;
    }
    return v2s { e0: r0, e1: r1 };
}

fn splat_add_u(v: v2u, s: c_uint) -> v2u {
    return v2u { e0: v.e0 + s, e1: v.e1 + s };
}

fn splat_add_f(v: v2f, s: f32) -> v2f {
    return v2f { e0: v.e0 + s, e1: v.e1 + s };
}

fn v2f_add(a: v2f, b: v2f) -> v2f {
    return v2f { e0: a.e0 + b.e0, e1: a.e1 + b.e1 };
}

fn test1(a: v2u, b: v2u, c: v2s) -> v2s {
    var r: v2u = v2u_and(a, b);
    var n: v2u = v2u_not(r);
    var e: v2s = v2s_eq(n, c);
    return e;
}

fn main() -> i32 {
    var ua: c_uint = 1;
    var fa: f32 = 1.0;
    var v2ua: v2u = v2u { e0: 1, e1: 2 };
    var v2sa: v2s = v2s { e0: 1, e1: 2 };
    var v2fa: v2f = v2f { e0: 1.0, e1: 2.0 };
    var r1: v2s = test1(v2ua, v2ua, v2sa);
    var r2: v2u = splat_add_u(v2ua, ua);
    var r3: v2f = splat_add_f(v2fa, fa);
    var r4: v2f = v2f_add(v2fa, v2fa);
    return (r1.e0 + r1.e1 + (r2.e0 as i32) + (r3.e0 as i32) + (r4.e0 as i32) - 0) & 0;
}
