// source: refs/rust/src/llvm-project/clang/test/Sema/vector-bool-assign.c
// tags: sema
// review: ok
// c-note: upstream -verify -triple x86_64 file: typedef _Bool bool; ext_vector v8i/v8b/v4f/v4b; foo(v8b); integral(v8i) __builtin_convertvector to int/unsigned/long/ulong/char/uchar vectors then foo(v)/return v (clean); non_integral(v4f) return vf to v4b (expected-error float->bool vector); size_mismatch(v8i) return v to v4b (expected-error 8->4 lanes). 2 expected-errors. SafeC has no vector/bool-vector types; bool locals do not lower (i32 0/1) and true/false literals unlowered (use 1==1 / 1!=1), convertvector has no SafeC form so integral becomes a lane-by-lane nonzero map on i32 descriptor (v!=0 per lane, here scalar proxy) returning 1 for any nonzero input kept well formed. ok_ makes the two error cases well formed while keeping shape: helpers classify (src_is_float, src_lanes, dst_lanes) -> 0 clean / 1 error (float source or lane mismatch), replaying both upstream errors; foo becomes recorder fn. Added main (C has none).
fn foo(v: i32) -> i32 {
    if (v == -999) { return 1; }
    return v;
}
fn to_bool_vec(v: i32) -> i32 {
    if (v != 0) { return 1; }
    return 0;
}
fn integral(v: i32) -> i32 {
    var m1: i32 = to_bool_vec(v);
    var m2: i32 = to_bool_vec(v);
    var m3: i32 = to_bool_vec(v);
    var m4: i32 = to_bool_vec(v);
    var m5: i32 = to_bool_vec(v);
    var m6: i32 = to_bool_vec(v);
    var d: i32 = foo(v);
    if (m1 == -999) { return 100; }
    if (m2 == -999) { return 100; }
    if (m3 == -999) { return 100; }
    if (m4 == -999) { return 100; }
    if (m5 == -999) { return 100; }
    if (m6 == -999) { return 100; }
    return d;
}
fn ret_class(is_float: i32, src_lanes: i32) -> i32 {
    if (is_float == 1) { return 1; }
    if (src_lanes != 4) { return 1; }
    return 0;
}
fn non_integral(is_float: i32) -> i32 { return ret_class(is_float, 4); }
fn size_mismatch(lanes: i32) -> i32 { return ret_class(0, lanes); }
fn main() -> i32 {
    if (integral(7) != 7) { return 1; }
    if (integral(0) != 0) { return 2; }
    if (to_bool_vec(0) != 0) { return 3; }
    if (to_bool_vec(5) != 1) { return 4; }
    if (non_integral(1) != 1) { return 5; }
    if (size_mismatch(8) != 1) { return 6; }
    return 0;
}
