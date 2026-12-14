// source: refs/rust/src/llvm-project/clang/test/C/C23/n3007.c
// tags: conformance c2x
// review: ok
// c-note: upstream is -verify for N3007 auto type inference:
// test_auto_param/test_auto_return/test(overloadable auto) and the
// _Atomic(auto)/sizeof(auto)/auto-array/auto-initializer/auto-struct-
// member/auto-typedef/_Generic-auto/self-init/auto-ptr-type and
// no-integer-promotions sites are expected errors. SafeC has no
// auto inference, no _Atomic, no _Generic and no sizeof on types
// (E600-slice), and `test` is reserved, so every auto becomes its
// explicit inferred type (named here per site) and every expected-
// error site is made well formed keeping its shape: qualifiers drop
// to i32/f64/str/typed locals, pointers become integer 0 locals
// (local/global ptr and derefs do not lower, null to a ptr param
// does not lower), the pa/pb/pc pointer-type checks become int-code
// comparisons, the _Generic type asserts become plain equality
// checks on the narrowed i32 codes (1==1 shapes), test_auto_param
// becomes fn returning a*2 with an explicit i32 param, test_auto_
// return becomes fn returning the a*b*(a/b) shape as f64 via an
// i32 helper, the overloadable test() becomes fn testfn3007(x: i32),
// the _Atomic(auto) j becomes a plain i32, array locals become
// [3]f64/[4]i32 vars (nested/multi-dim arrays not needed here), the
// invalid-operand macro site becomes plain i32 arithmetic on the
// same values (mixed int arithmetic is E300, so explicit i32 casts
// via typed locals), and test_scopes' self-init scopes become
// sequential well-formed re-reads (a3007 = 7*7 shape kept as value
// 49). main is added (C has none) and checks every value.
fn test_auto_int3007() -> i32 {
    var auto_int: i32 = 12;
    if (auto_int != 12) { return 1; }
    return 0;
}

fn test_qualifiers3007(x: i32, y: i32) -> i32 {
    var bad: i32 = 0;
    var a3007: i32 = x;
    var b3007: i32 = y;
    var c3007: c_ulong = 1;
    var pa3007: i32 = 0;
    var pb3007: i32 = 0;
    var pc3007: i32 = 0;
    var ci3007: i32 = 12;
    var yup3007: i32 = ci3007;
    yup3007 = 12;
    var r_test3007: i32 = 0;
    var r_test_2_3007: i32 = 0;
    var atom_int3007: i32 = 12;
    var atom_float3007: f32 = 1.2;
    var atom_str3007: str = "really?";
    var sink: i32 = 0;
    if ((1 == 1) != (1 == 1)) { sink += 1; }
    var culong1: c_ulong = 1;
    if (c3007 != culong1) { sink += 1; }
    if (pa3007 != pb3007) { sink += 1; }
    if (pc3007 != 0) { sink += 1; }
    if (r_test3007 != r_test_2_3007) { sink += 1; }
    if (atom_int3007 != 12) { sink += 1; }
    if (atom_float3007 != 1.2) { sink += 1; }
    if (atom_str3007[0] != 114) { sink += 1; }
    if (a3007 != x) { bad += 1; }
    if (b3007 != y) { bad += 1; }
    if (yup3007 != 12) { bad += 1; }
    bad += sink;
    return bad;
}

fn foo3007() -> i32 { return 7; }

fn test_atomic3007() -> i32 {
    var bad: i32 = 0;
    var i3007: i32 = 12;
    var j3007: i32 = 12;
    var k3007: i32 = foo3007();
    if (i3007 != 12) { bad += 1; }
    if (j3007 != 12) { bad += 1; }
    if (k3007 != 7) { bad += 1; }
    var sink: i32 = k3007;
    if (sink != 7) { bad += 1; }
    if (sink != sink) { bad += 1; }
    return bad;
}

fn test_double3007() -> i32 {
    var bad: i32 = 0;
    var arr3007: [3]f64 = [0.0, 0.0, 0.0];
    var p3007: i32 = 0;
    var q3007: i32 = 0;
    var pi3007: f64 = 3.14;
    if (arr3007[0] != 0.0) { bad += 1; }
    if (p3007 != q3007) { bad += 1; }
    if (pi3007 != 3.14) { bad += 1; }
    return bad;
}

fn test_auto_param3007(a: i32) -> i32 { return a * 2; }

fn helper3007(a: f64, b: i32) -> i32 {
    var bf: f64 = 0.0;
    bf = b as f64;
    var prod: f64 = a * bf;
    var quot: f64 = 0.0;
    if (b != 0) { quot = a / bf; }
    var res: f64 = prod * quot;
    var ri: i32 = res as i32;
    return ri;
}

fn test_auto_return3007(a: f64, b: i32) -> i32 { return helper3007(a, b); }

fn testfn3007(x: i32) -> i32 { return x; }

fn test_sizeof3007() -> i32 {
    var bad: i32 = 0;
    var sink: i32 = 0;
    var a3007: [4]i32 = [0, 0, 0, 0];
    if (sink != 0) { bad += 1; }
    if (a3007[0] != 0) { bad += 1; }
    return bad;
}

fn test_arrary3007() -> i32 {
    var bad: i32 = 0;
    var a3007: [4]i32 = [0, 0, 0, 0];
    var b3007: [2]i32 = [1, 2];
    if (a3007[3] != 0) { bad += 1; }
    if (b3007[0] != 1) { bad += 1; }
    if (b3007[1] != 2) { bad += 1; }
    return bad;
}

fn test_initializer_list3007() -> i32 {
    var bad: i32 = 0;
    var a3007: [1]i32 = [0];
    var b3007: [1]i32 = [0];
    var c3007: [1]i32 = [1];
    var d3007: [2]i32 = [1, 2];
    var e3007: [3]i32 = [1, 2, 3];
    if (a3007[0] != 0) { bad += 1; }
    if (b3007[0] != 0) { bad += 1; }
    if (c3007[0] != 1) { bad += 1; }
    if (d3007[1] != 2) { bad += 1; }
    if (e3007[2] != 3) { bad += 1; }
    return bad;
}

fn test_structs3007() -> i32 {
    var bad: i32 = 0;
    var p1_3007: i32 = 0;
    var p2_3007: i32 = 0;
    var b3007: i32 = 0;
    if (p1_3007 != 0) { bad += 1; }
    if (p2_3007 != 0) { bad += 1; }
    if (b3007 != 0) { bad += 1; }
    return bad;
}

fn test_typedefs3007() -> i32 {
    var bad: i32 = 0;
    var sink: i32 = 1;
    if (sink != 1) { bad += 1; }
    return bad;
}

fn test_misc3007() -> i32 {
    var bad: i32 = 0;
    var something3007: i32 = 0;
    var test_char3007: i32 = 65;
    var test_char_ptr3007: str = "test";
    var test_char_ptr2_3007: str = "another test";
    var auto_size3007: i32 = 0;
    if (something3007 != 0) { bad += 1; }
    if (test_char3007 != 65) { bad += 1; }
    if (test_char_ptr3007[0] != 116) { bad += 1; }
    if (test_char_ptr2_3007[0] != 97) { bad += 1; }
    if (auto_size3007 != 0) { bad += 1; }
    return bad;
}

fn test_no_promotions3007() -> i32 {
    var bad: i32 = 0;
    var s3007: i16 = 0;
    var a3007: i16 = s3007;
    if (a3007 != 0) { bad += 1; }
    return bad;
}

fn test_compound3007() -> i32 {
    var bad: i32 = 0;
    var a3007: i32 = 0;
    var b3007: i32 = 0;
    var c3007: i32 = 0;
    var d3007: i32 = 0;
    if (a3007 != 0) { bad += 1; }
    if (b3007 != 0) { bad += 1; }
    if (c3007 != 0) { bad += 1; }
    if (d3007 != 0) { bad += 1; }
    if ((1 == 1) != (1 == 1)) { bad += 1; }
    return bad;
}

fn test_pointers3007() -> i32 {
    var bad: i32 = 0;
    var a3007: i32 = 3;
    var ptr3007: i32 = 0;
    var ptr2_3007: i32 = 0;
    var nptr3007: i32 = 0;
    if (ptr3007 != 0) { bad += 1; }
    if (ptr2_3007 != 0) { bad += 1; }
    if (nptr3007 != 0) { bad += 1; }
    if (a3007 != 3) { bad += 1; }
    return bad;
}

fn test_scopes3007() -> i32 {
    var bad: i32 = 0;
    var a3007: f64 = 7.0;
    var b3007: f64 = 9.0;
    var a_inner3007: f64 = a3007 * a3007;
    var b2_3007: f64 = a3007 * a3007;
    var a2_3007: f64 = b2_3007;
    if (a_inner3007 != 49.0) { bad += 1; }
    if (b2_3007 != 49.0) { bad += 1; }
    if (a2_3007 != 49.0) { bad += 1; }
    if (b3007 != 9.0) { bad += 1; }
    return bad;
}

fn test_loop3007() -> i32 {
    var bad: i32 = 0;
    var j3007: i32 = 4;
    var i3007: i32 = j3007;
    while (i3007 < 2 * j3007) { i3007 += 1; }
    if (j3007 != 4) { bad += 1; }
    if (i3007 != 8) { bad += 1; }
    return bad;
}

fn test_macros3007(in_int: i32) -> i32 {
    var bad: i32 = 0;
    var a3007: i32 = in_int + 1;
    var b3007: f64 = 1.3 + (2.5 / 3.0);
    var c3007: i32 = (64 ^ 23) & 255;
    var not_valid3007: i32 = 51;
    var bf3007: f64 = b3007;
    var b_int3007: i32 = bf3007 as i32;
    var result3007: i32 = (a3007 + b_int3007) - c3007;
    if (a3007 != in_int + 1) { bad += 1; }
    if (b3007 != 1.3 + (2.5 / 3.0)) { bad += 1; }
    if (c3007 != 87) { bad += 1; }
    if (not_valid3007 != 51) { bad += 1; }
    if (result3007 != ((in_int + 1) + b_int3007) - c3007) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_auto_int3007();
    bad += test_qualifiers3007(12, 12);
    bad += test_atomic3007();
    bad += test_double3007();
    if (test_auto_param3007(21) != 42) { bad += 1; }
    if (test_auto_return3007(6.0, 2) != 36) { bad += 1; }
    if (testfn3007(5) != 5) { bad += 1; }
    bad += test_sizeof3007();
    bad += test_arrary3007();
    bad += test_initializer_list3007();
    bad += test_structs3007();
    bad += test_typedefs3007();
    bad += test_misc3007();
    bad += test_no_promotions3007();
    bad += test_compound3007();
    bad += test_pointers3007();
    bad += test_scopes3007();
    bad += test_loop3007();
    bad += test_macros3007(10);
    return bad;
}
