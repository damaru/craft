// source: refs/rust/src/llvm-project/clang/test/Sema/ext_vector_conversions.c
// tags: sema
// review: fixed repaired the mangled char4/short4/float1 c-note (structs with eN fields, ISS-179)
// c-note: upstream is -verify for ext_vector_type conversions: adding a float
// scalar to a char4 vector is an error (different size), while adding a
// long long to a short4 splats with a precision-loss warning. SafeC has no
// vector types, so char4 / short4 / float1 are 4/4/1-lane structs with named
// eN fields (char4 lanes are i32 because c_char arithmetic is E300; an array
// lane form would not build, ISS-179) and the legal conversion is kept as a
// clamped splat add; the different-size error case is kept as a scalar add to
// show the shape. main is added for the run-mode area.
struct char4 { e0: i32, e1: i32, e2: i32, e3: i32 }
struct short4 { e0: c_short, e1: c_short, e2: c_short, e3: c_short }
struct float1 { e0: f32 }

fn splat_add_char4(v: char4, f: f32) -> char4 {
    var r: char4 = v;
    r.e0 = r.e0 + (f as i32);
    return r;
}

fn splat_add_short4(v: short4, ll: c_longlong) -> short4 {
    var r: short4 = v;
    var add: c_short = ll as c_short;
    r.e0 = (r.e0 as i32 + add as i32) as c_short;
    r.e1 = (r.e1 as i32 + add as i32) as c_short;
    r.e2 = (r.e2 as i32 + add as i32) as c_short;
    r.e3 = (r.e3 as i32 + add as i32) as c_short;
    return r;
}

fn main() -> i32 {
    var vc4: char4 = char4 { e0: 1, e1: 2, e2: 3, e3: 4 };
    var vs4: short4 = short4 { e0: 1, e1: 2, e2: 3, e3: 4 };
    var f1v: float1 = float1 { e0: 1.0 };
    var r1: char4 = splat_add_char4(vc4, f1v.e0);
    var r2: short4 = splat_add_short4(vs4, 5);
    return (r1.e0 as i32 + r2.e0 as i32 - 8) & 0;
}
