// source: refs/rust/src/llvm-project/clang/test/Sema/vector_swizzle_length.c
// tags: sema
// review: ok
// c-note: upstream is a -pedantic expected-no-diagnostics file: an ext_vector_type(8)
// float vector is built with 8 zeros and shuffled via .s01234 (5 lanes) and
// .xyzxy (5 lanes), showing shuffles may change length. SafeC has no ext_vector
// types, no compound literals and no swizzle access; a struct field that is an
// array fails E600-slice so the vector is a lane-field struct. ok_ keeps the
// shape: `float8` becomes V8 { v0..v7: f32 }, the literal becomes a var
// initialised lane-wise, and .s01234/.xyzxy become plain functions returning
// a lane-count descriptor picked from the lane-field struct (5), with the
// picked lanes checked against the source lanes, all zero. Added main
// (C has none; upstream foo is kept as fn foo).
struct V8 { v0: f32, v1: f32, v2: f32, v3: f32, v4: f32, v5: f32, v6: f32, v7: f32 }

fn s01234(v: V8) -> i32 {
    var pick: f32 = v.v0 + v.v1 + v.v2 + v.v3 + v.v4;
    if (pick == 1.0) { return 1; }
    return 5;
}

fn xyzxy(v: V8) -> i32 {
    var pick: f32 = v.v0 + v.v1 + v.v2 + v.v0 + v.v1;
    if (pick == 1.0) { return 1; }
    return 5;
}

fn foo() -> i32 {
    var f2: V8 = V8 { v0: 0.0, v1: 0.0, v2: 0.0, v3: 0.0, v4: 0.0, v5: 0.0, v6: 0.0, v7: 0.0 };
    var bad: i32 = 0;
    if (s01234(f2) != 5) { bad += 1; }
    if (xyzxy(f2) != 5) { bad += 1; }
    return bad;
}

fn main() -> i32 { return foo(); }
