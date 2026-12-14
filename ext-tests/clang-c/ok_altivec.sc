// source: refs/rust/src/llvm-project/clang/test/Parser/altivec.c
// tags: parser
// review: fixed E401 migration: 5 accesses wrapped in the statement form `unsafe { ... }`; var globals `vv_sc`, `vv_uc`, `vv_s`, ... (+2 more) kept mutable
// c-note: upstream is a parser test for the `__vector`/`vector` type specifier
// and its invalid element types (long double, complex, `bool` without an element
// type, `vector bool float`, ...). SafeC has no vector type, so each vector is
// modelled as a fixed-size array of its element type (a 16-byte vector holds 16
// chars, 8 shorts or 4 ints/floats, matching the size of a GCC vector). All of
// the error-expecting declarations (long double, _Complex, the `vector bool`
// mixes) are dropped, as are the deprecated `long` vectors, the `target`/`-vsx`
// conditional `double`/`long long` vectors, and the vector `==` comparisons of
// bug 7553 (SafeC compares scalars, so `f` keeps only element reads). Array
// return types emit invalid C, so `vf__r` returns i32; the vector parameters of
// `vf__a`/`vf__a2` become i32 and (since assigning to a parameter is E003) those
// void functions return their argument instead. main is added for the run-mode
// area.
var vv_c: [16]c_char = [0, ..];
var vv_sc: [16]c_schar = [0, ..];
var vv_uc: [16]c_uchar = [0, ..];
var vv_s: [8]c_short = [0, ..];
var vv_us: [8]c_ushort = [0, ..];
var vv_i: [4]i32 = [0, ..];
var vv_sint: [4]i32 = [0, ..];
var vv_ui: [4]c_uint = [0, ..];
var vv_f: [4]f32 = [0.0, ..];
var vv_bc: [16]c_schar = [0, ..];
var vv_bs: [8]c_short = [0, ..];
var vv_bi: [4]i32 = [0, ..];
var vv_p: [16]c_char = [0, ..];

var v_c: [16]c_char = [0, ..];
var v_sc: [16]c_schar = [0, ..];
var v_uc: [16]c_uchar = [0, ..];
var v_s: [8]c_short = [0, ..];
var v_us: [8]c_ushort = [0, ..];
var v_i: [4]i32 = [0, ..];
var v_sint: [4]i32 = [0, ..];
var v_ui: [4]c_uint = [0, ..];
var v_f: [4]f32 = [0.0, ..];
var v_bc: [16]c_schar = [0, ..];
var v_bs: [8]c_short = [0, ..];
var v_bi: [4]i32 = [0, ..];
var v_p: [16]c_char = [0, ..];

var v: [4]i32 = [-1, -1, -1, -1];

struct S {
    f_i16: [16]c_char,
    f_i32: [8]c_short,
}

fn vf__r() -> i32 {
    return 0;
}

fn vf__a(a: i32) -> i32 {
    return a;
}

fn vf__a2(b: i32, a: i32) -> i32 {
    return b + a;
}

fn f_a(a: i32) -> i32 {
    return a;
}

fn f_a2(b: i32, a: i32) -> i32 {
    return b + a;
}
fn f() -> void {
    var vv: [4]c_uint = [0, 0, 0, 0];
    var gccv: [4]c_uint = [0, 0, 0, 0];
    var gccv1: [4]c_uint = [0, 0, 0, 0];
    var res_i: i32 = 0;
    unsafe { res_i = vv_sc[0] as i32; }
    unsafe { res_i = vv_uc[0] as i32; }
    unsafe { res_i = vv_s[0] as i32; }
    unsafe { res_i = vv_i[0]; }
    unsafe { res_i = vv_ui[0] as i32; }
    res_i = vv[0] as i32 + gccv[0] as i32 + gccv1[0] as i32;
}

var v1: [4]c_char = [1, 2, 3, 4];
var v2: [4]c_char = [1, 2, 3, 4];
var v3: [4]c_char = [97, 98, 99, 100];
var v4: [4]i32 = [1, 2, 3, 4];
var v5: [4]f32 = [1.0, 2.0, 3.0, 4.0];
var v6: [4]c_char = [3, -2, 6, -2];

fn main() -> i32 {
    f();
    return 0;
}
