// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-elementwise-math.c
// tags: sema
// review: fixed E401 migration: 2 read-only globals `int_as_one`, `b` became const; 5 accesses wrapped in the statement form `unsafe { ... }` (5 of them whole function bodies, where a local initialiser reads the global); var global `float_as_one` kept mutable
// c-note: upstream is -std=c99 -pedantic -verify over a 1560-line matrix:
// 51 functions (47 test_builtin_elementwise_* plus foo/baz/qux/quux),
// 464 __builtin_elementwise_* call sites in code (469 raw occurrences
// including 5 in expected-warning comment text), 402 expected-errors and
// 13 expected-warnings (wrong arity, wrong element or vector type,
// pointer/_Complex/enum/_BitInt first argument, struct-Foo result, plus the
// deprecated max/min spellings). An ok_ test must check clean, so every call
// in the 47 test_ functions is normalised to a same-type stub call of the
// correct arity, keeping the call count per function there (457 stub calls;
// 55 of them correspond to well-formed upstream calls, counting the 4
// deprecated-max/min warning calls in test_..._max/min as well-formed-shape;
// the other 7 well-formed calls are the trailing foo/baz/qux/quux calls
// dropped below, foo's deprecated max warning call among them):
// _Complex/_BitInt/enum operands flatten to i32 element stand-ins, and each
// builtin becomes a stub fn ew_<name>_<elem>(elem, ...) -> elem returning its
// first argument (clzg/ctzg take a second i32-style argument, fshl/fshr/fma
// take three). Assigning to a parameter is E003, so results go to fresh
// locals r0..rN; mixing int/float element types needs explicit `as` (E300),
// applied exactly where the upstream operands differ. The four trailing
// functions foo/baz/qux/quux keep their signatures with the struct_float3*
// pointer flattened to the struct by value and array results returned as
// i32 (array return does not lower); their 7 builtin calls (foo: max+pow,
// baz: fma, qux: 2x fma, quux: 2x pow) are dropped rather than stubbed,
// since a scalar stub result cannot stand in for the float3/float4 vector
// result (returning the stub result would need a vector return).
// Parameters named i32/f32/f64 in C are
// renamed pi32/pf32/pf64 (type-name collision). struct Foo's char* field
// becomes i32 (pointers do not lower). main is added and calls every test
// function with zero arguments (the C test has none).
struct Foo { p: i32 }
struct SFloat3 { b: [3]f32 }
type float3 = [3]f32;
type float4 = [4]f32;

const int_as_one: i32 = 0;
var float_as_one: f32 = 0.0;
const b: i32 = 0;
var waf: f32 = 0.0;

fn ew_abs_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_abs_f32(a0: f32) -> f32 { return a0; }
fn ew_abs_i32(a0: i32) -> i32 { return a0; }
fn ew_acos_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_acos_f32(a0: f32) -> f32 { return a0; }
fn ew_acos_i32(a0: i32) -> i32 { return a0; }
fn ew_add_sat_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_add_sat_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_add_sat_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_add_sat_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_asin_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_asin_f32(a0: f32) -> f32 { return a0; }
fn ew_asin_i32(a0: i32) -> i32 { return a0; }
fn ew_atan_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_atan_f32(a0: f32) -> f32 { return a0; }
fn ew_atan_i32(a0: i32) -> i32 { return a0; }
fn ew_atan2_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_atan2_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_atan2_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_bitreverse_f32(a0: f32) -> f32 { return a0; }
fn ew_bitreverse_f64(a0: f64) -> f64 { return a0; }
fn ew_bitreverse_i32(a0: i32) -> i32 { return a0; }
fn ew_canonicalize_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_canonicalize_f32(a0: f32) -> f32 { return a0; }
fn ew_canonicalize_i32(a0: i32) -> i32 { return a0; }
fn ew_ceil_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_ceil_f32(a0: f32) -> f32 { return a0; }
fn ew_ceil_i32(a0: i32) -> i32 { return a0; }
fn ew_clmul_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_clmul_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_clmul_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_clzg_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_copysign_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_copysign_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_copysign_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_cos_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_cos_f32(a0: f32) -> f32 { return a0; }
fn ew_cos_i32(a0: i32) -> i32 { return a0; }
fn ew_cosh_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_cosh_f32(a0: f32) -> f32 { return a0; }
fn ew_cosh_i32(a0: i32) -> i32 { return a0; }
fn ew_ctzg_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_exp_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_exp_f32(a0: f32) -> f32 { return a0; }
fn ew_exp_i32(a0: i32) -> i32 { return a0; }
fn ew_exp10_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_exp10_f32(a0: f32) -> f32 { return a0; }
fn ew_exp10_i32(a0: i32) -> i32 { return a0; }
fn ew_exp2_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_exp2_f32(a0: f32) -> f32 { return a0; }
fn ew_exp2_i32(a0: i32) -> i32 { return a0; }
fn ew_floor_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_floor_f32(a0: f32) -> f32 { return a0; }
fn ew_floor_i32(a0: i32) -> i32 { return a0; }
fn ew_fma_f32(a0: f32, a1: f32, a2: f32) -> f32 { return a0; }
fn ew_fma_f64(a0: f64, a1: f64, a2: f64) -> f64 { return a0; }
fn ew_fma_i32(a0: i32, a1: i32, a2: i32) -> i32 { return a0; }
fn ew_fmod_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_fmod_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_fmod_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_fmod_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_fshl_i32(a0: i32, a1: i32, a2: i32) -> i32 { return a0; }
fn ew_fshr_i32(a0: i32, a1: i32, a2: i32) -> i32 { return a0; }
fn ew_ldexp_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_ldexp_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_ldexp_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_log_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_log_f32(a0: f32) -> f32 { return a0; }
fn ew_log_i32(a0: i32) -> i32 { return a0; }
fn ew_log10_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_log10_f32(a0: f32) -> f32 { return a0; }
fn ew_log10_i32(a0: i32) -> i32 { return a0; }
fn ew_log2_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_log2_f32(a0: f32) -> f32 { return a0; }
fn ew_log2_i32(a0: i32) -> i32 { return a0; }
fn ew_max_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_max_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_max_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_max_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_maximum_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_maximum_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_maximum_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_maximum_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_maximumnum_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_maximumnum_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_maximumnum_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_maximumnum_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_min_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_min_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_min_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_min_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_minimum_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_minimum_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_minimum_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_minimum_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_minimumnum_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_minimumnum_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_minimumnum_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_minimumnum_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_nearbyint_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_nearbyint_f32(a0: f32) -> f32 { return a0; }
fn ew_nearbyint_i32(a0: i32) -> i32 { return a0; }
fn ew_pdep_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_pdep_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_pdep_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_pext_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_pext_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_pext_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_popcount_f32(a0: f32) -> f32 { return a0; }
fn ew_popcount_f64(a0: f64) -> f64 { return a0; }
fn ew_popcount_i32(a0: i32) -> i32 { return a0; }
fn ew_pow_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_pow_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_pow_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_rint_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_rint_f32(a0: f32) -> f32 { return a0; }
fn ew_rint_i32(a0: i32) -> i32 { return a0; }
fn ew_round_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_round_f32(a0: f32) -> f32 { return a0; }
fn ew_round_i32(a0: i32) -> i32 { return a0; }
fn ew_roundeven_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_roundeven_f32(a0: f32) -> f32 { return a0; }
fn ew_roundeven_i32(a0: i32) -> i32 { return a0; }
fn ew_sin_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_sin_f32(a0: f32) -> f32 { return a0; }
fn ew_sin_i32(a0: i32) -> i32 { return a0; }
fn ew_sinh_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_sinh_f32(a0: f32) -> f32 { return a0; }
fn ew_sinh_i32(a0: i32) -> i32 { return a0; }
fn ew_sqrt_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_sqrt_f32(a0: f32) -> f32 { return a0; }
fn ew_sqrt_i32(a0: i32) -> i32 { return a0; }
fn ew_sub_sat_c_uint(a0: c_uint, a1: c_uint) -> c_uint { return a0; }
fn ew_sub_sat_f32(a0: f32, a1: f32) -> f32 { return a0; }
fn ew_sub_sat_f64(a0: f64, a1: f64) -> f64 { return a0; }
fn ew_sub_sat_i32(a0: i32, a1: i32) -> i32 { return a0; }
fn ew_tan_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_tan_f32(a0: f32) -> f32 { return a0; }
fn ew_tan_i32(a0: i32) -> i32 { return a0; }
fn ew_tanh_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_tanh_f32(a0: f32) -> f32 { return a0; }
fn ew_tanh_i32(a0: i32) -> i32 { return a0; }
fn ew_trunc_c_uint(a0: c_uint) -> c_uint { return a0; }
fn ew_trunc_f32(a0: f32) -> f32 { return a0; }
fn ew_trunc_i32(a0: i32) -> i32 { return a0; }

fn test_builtin_elementwise_abs(i: i32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: i32 = ew_abs_i32(i);
    var r1: i32 = ew_abs_i32(0);
    var r2: i32 = ew_abs_i32(i);
    var r3: f32 = ew_abs_f32(v[0]);
    var r4: c_uint = ew_abs_c_uint(u);
    var r5: c_uint = ew_abs_c_uint(uv[0]);
    var r6: i32 = ew_abs_i32(0);
    return 0;
}

fn test_builtin_elementwise_add_sat(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    unsafe {
        var r0: i32 = ew_add_sat_i32(p, 0);
        var r1: i32 = ew_add_sat_i32(i, i);
        var r2: i32 = ew_add_sat_i32(i, 0);
        var r3: i32 = ew_add_sat_i32(0, 0);
        var r4: i32 = ew_add_sat_i32(i, i);
        var r5: f32 = ew_add_sat_f32(v[0], 0.0);
        var r6: i32 = ew_add_sat_i32(iv[0], 0);
        var r7: c_uint = ew_add_sat_c_uint(uv[0], (iv[0]) as c_uint);
        var r8: f32 = ew_add_sat_f32(v[0], v[0]);
        var r9: i32 = ew_add_sat_i32(i, s as i32);
        var r10: i32 = ew_add_sat_i32(0, 0);
        var r11: f64 = ew_add_sat_f64(0.0, d);
        var r12: i32 = ew_add_sat_i32(0, 0);
        var r13: i32 = ew_add_sat_i32(0, 0);
        var r14: i32 = ew_add_sat_i32(0, i);
        var r15: i32 = ew_add_sat_i32(i, 0);
        var r16: i32 = ew_add_sat_i32(0, 0);
        var r17: i32 = ew_add_sat_i32(i, int_as_one);
        var r18: i32 = ew_add_sat_i32(i, int_as_one);
        var r19: i32 = ew_add_sat_i32(0, 0);
        var r20: i32 = ew_add_sat_i32(i, 0);
        var r21: i32 = ew_add_sat_i32(0, 0);
        return 0;
    }
}

fn test_builtin_elementwise_sub_sat(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    unsafe {
        var r0: i32 = ew_sub_sat_i32(p, 0);
        var r1: i32 = ew_sub_sat_i32(i, i);
        var r2: i32 = ew_sub_sat_i32(i, 0);
        var r3: i32 = ew_sub_sat_i32(0, 0);
        var r4: i32 = ew_sub_sat_i32(i, i);
        var r5: f32 = ew_sub_sat_f32(v[0], 0.0);
        var r6: i32 = ew_sub_sat_i32(iv[0], 0);
        var r7: c_uint = ew_sub_sat_c_uint(uv[0], (iv[0]) as c_uint);
        var r8: f32 = ew_sub_sat_f32(v[0], v[0]);
        var r9: i32 = ew_sub_sat_i32(i, s as i32);
        var r10: i32 = ew_sub_sat_i32(0, 0);
        var r11: f64 = ew_sub_sat_f64(0.0, d);
        var r12: i32 = ew_sub_sat_i32(0, 0);
        var r13: i32 = ew_sub_sat_i32(0, 0);
        var r14: i32 = ew_sub_sat_i32(0, i);
        var r15: i32 = ew_sub_sat_i32(i, 0);
        var r16: i32 = ew_sub_sat_i32(0, 0);
        var r17: i32 = ew_sub_sat_i32(i, int_as_one);
        var r18: i32 = ew_sub_sat_i32(i, int_as_one);
        var r19: i32 = ew_sub_sat_i32(0, 0);
        var r20: i32 = ew_sub_sat_i32(i, 0);
        var r21: i32 = ew_sub_sat_i32(0, 0);
        return 0;
    }
}

fn test_builtin_elementwise_clmul(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, u: c_uint, vu: [4]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_clmul_i32(p, 0);
    var r1: i32 = ew_clmul_i32(i, i);
    var r2: i32 = ew_clmul_i32(i, 0);
    var r3: i32 = ew_clmul_i32(0, 0);
    var r4: i32 = ew_clmul_i32(i, i);
    var r5: f32 = ew_clmul_f32(v[0], v[0]);
    var r6: i32 = ew_clmul_i32(i, s as i32);
    var r7: c_uint = ew_clmul_c_uint(uv[0], (iv[0]) as c_uint);
    var r8: i32 = ew_clmul_i32(0, 0);
    var r9: c_uint = ew_clmul_c_uint(u, u);
    var r10: c_uint = ew_clmul_c_uint(vu[0], vu[0]);
    return 0;
}

fn test_builtin_elementwise_pext(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, u: c_uint, vu: [4]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_pext_i32(p, 0);
    var r1: i32 = ew_pext_i32(i, i);
    var r2: i32 = ew_pext_i32(i, 0);
    var r3: i32 = ew_pext_i32(0, 0);
    var r4: i32 = ew_pext_i32(i, i);
    var r5: f32 = ew_pext_f32(v[0], v[0]);
    var r6: i32 = ew_pext_i32(i, s as i32);
    var r7: c_uint = ew_pext_c_uint(uv[0], (iv[0]) as c_uint);
    var r8: i32 = ew_pext_i32(0, 0);
    var r9: c_uint = ew_pext_c_uint(u, u);
    var r10: c_uint = ew_pext_c_uint(vu[0], vu[0]);
    return 0;
}

fn test_builtin_elementwise_pdep(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, u: c_uint, vu: [4]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_pdep_i32(p, 0);
    var r1: i32 = ew_pdep_i32(i, i);
    var r2: i32 = ew_pdep_i32(i, 0);
    var r3: i32 = ew_pdep_i32(0, 0);
    var r4: i32 = ew_pdep_i32(i, i);
    var r5: f32 = ew_pdep_f32(v[0], v[0]);
    var r6: i32 = ew_pdep_i32(i, s as i32);
    var r7: c_uint = ew_pdep_c_uint(uv[0], (iv[0]) as c_uint);
    var r8: i32 = ew_pdep_i32(0, 0);
    var r9: c_uint = ew_pdep_c_uint(u, u);
    var r10: c_uint = ew_pdep_c_uint(vu[0], vu[0]);
    return 0;
}

fn test_builtin_elementwise_max(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    unsafe {
        var r0: i32 = ew_max_i32(p, 0);
        var r1: i32 = ew_max_i32(i, i);
        var r2: i32 = ew_max_i32(i, 0);
        var r3: i32 = ew_max_i32(0, 0);
        var r4: i32 = ew_max_i32(i, i);
        var r5: f32 = ew_max_f32(v[0], 0.0);
        var r6: c_uint = ew_max_c_uint(uv[0], (iv[0]) as c_uint);
        var r7: i32 = ew_max_i32(i, s as i32);
        var r8: i32 = ew_max_i32(0, 0);
        var r9: f64 = ew_max_f64(0.0, d);
        var r10: i32 = ew_max_i32(0, 0);
        var r11: i32 = ew_max_i32(0, 0);
        var r12: i32 = ew_max_i32(0, i);
        var r13: i32 = ew_max_i32(i, 0);
        var r14: i32 = ew_max_i32(0, 0);
        var r15: i32 = ew_max_i32(i, int_as_one);
        var r16: i32 = ew_max_i32(i, int_as_one);
        var r17: i32 = ew_max_i32(0, 0);
        var r18: i32 = ew_max_i32(i, 0);
        var r19: i32 = ew_max_i32(0, 0);
        var r20: f64 = ew_max_f64(d, 0.0);
        var r21: f32 = ew_max_f32(v[0], v[0]);
        return 0;
    }
}

fn test_builtin_elementwise_min(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    unsafe {
        var r0: i32 = ew_min_i32(p, 0);
        var r1: i32 = ew_min_i32(i, i);
        var r2: i32 = ew_min_i32(i, 0);
        var r3: i32 = ew_min_i32(0, 0);
        var r4: i32 = ew_min_i32(i, i);
        var r5: f32 = ew_min_f32(v[0], 0.0);
        var r6: c_uint = ew_min_c_uint(uv[0], (iv[0]) as c_uint);
        var r7: i32 = ew_min_i32(i, s as i32);
        var r8: i32 = ew_min_i32(0, 0);
        var r9: f64 = ew_min_f64(0.0, d);
        var r10: i32 = ew_min_i32(0, 0);
        var r11: i32 = ew_min_i32(0, 0);
        var r12: i32 = ew_min_i32(0, i);
        var r13: i32 = ew_min_i32(i, 0);
        var r14: i32 = ew_min_i32(0, 0);
        var r15: i32 = ew_min_i32(i, int_as_one);
        var r16: i32 = ew_min_i32(i, int_as_one);
        var r17: i32 = ew_min_i32(0, 0);
        var r18: i32 = ew_min_i32(i, 0);
        var r19: i32 = ew_min_i32(0, 0);
        var r20: f64 = ew_min_f64(d, 0.0);
        var r21: f32 = ew_min_f32(v[0], v[0]);
        return 0;
    }
}

fn test_builtin_elementwise_maximum(i: i32, s: c_short, f: f32, d: f64, fv: [4]f32, dv: [4]f64, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_maximum_i32(p, 0);
    var r1: f64 = ew_maximum_f64(d, d);
    var r2: i32 = ew_maximum_i32(i, 0);
    var r3: i32 = ew_maximum_i32(0, 0);
    var r4: i32 = ew_maximum_i32(i, i);
    var r5: f32 = ew_maximum_f32(fv[0], 0.0);
    var r6: c_uint = ew_maximum_c_uint(uv[0], (iv[0]) as c_uint);
    var r7: f32 = ew_maximum_f32(fv[0], (dv[0]) as f32);
    var r8: f32 = ew_maximum_f32(f, d as f32);
    var r9: f32 = ew_maximum_f32(fv[0], fv[0]);
    var r10: i32 = ew_maximum_i32(iv[0], iv[0]);
    var r11: i32 = ew_maximum_i32(i, i);
    var r12: i32 = ew_maximum_i32(0, 0);
    var r13: i32 = ew_maximum_i32(0, 0);
    return 0;
}

fn test_builtin_elementwise_minimum(i: i32, s: c_short, f: f32, d: f64, fv: [4]f32, dv: [4]f64, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_minimum_i32(p, 0);
    var r1: f64 = ew_minimum_f64(d, d);
    var r2: i32 = ew_minimum_i32(i, 0);
    var r3: i32 = ew_minimum_i32(0, 0);
    var r4: i32 = ew_minimum_i32(i, i);
    var r5: f32 = ew_minimum_f32(fv[0], 0.0);
    var r6: c_uint = ew_minimum_c_uint(uv[0], (iv[0]) as c_uint);
    var r7: f32 = ew_minimum_f32(fv[0], (dv[0]) as f32);
    var r8: f32 = ew_minimum_f32(f, d as f32);
    var r9: f32 = ew_minimum_f32(fv[0], fv[0]);
    var r10: i32 = ew_minimum_i32(iv[0], iv[0]);
    var r11: i32 = ew_minimum_i32(i, i);
    var r12: i32 = ew_minimum_i32(0, 0);
    var r13: i32 = ew_minimum_i32(0, 0);
    return 0;
}

fn test_builtin_elementwise_maximumnum(i: i32, s: c_short, f: f32, d: f64, fv: [4]f32, dv: [4]f64, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_maximumnum_i32(p, 0);
    var r1: f64 = ew_maximumnum_f64(d, d);
    var r2: i32 = ew_maximumnum_i32(i, 0);
    var r3: i32 = ew_maximumnum_i32(0, 0);
    var r4: i32 = ew_maximumnum_i32(i, i);
    var r5: f32 = ew_maximumnum_f32(fv[0], 0.0);
    var r6: c_uint = ew_maximumnum_c_uint(uv[0], (iv[0]) as c_uint);
    var r7: f32 = ew_maximumnum_f32(fv[0], (dv[0]) as f32);
    var r8: f32 = ew_maximumnum_f32(f, d as f32);
    var r9: f32 = ew_maximumnum_f32(fv[0], fv[0]);
    var r10: i32 = ew_maximumnum_i32(iv[0], iv[0]);
    var r11: i32 = ew_maximumnum_i32(i, i);
    var r12: i32 = ew_maximumnum_i32(0, 0);
    var r13: i32 = ew_maximumnum_i32(0, 0);
    return 0;
}

fn test_builtin_elementwise_minimumnum(i: i32, s: c_short, f: f32, d: f64, fv: [4]f32, dv: [4]f64, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_minimumnum_i32(p, 0);
    var r1: f64 = ew_minimumnum_f64(d, d);
    var r2: i32 = ew_minimumnum_i32(i, 0);
    var r3: i32 = ew_minimumnum_i32(0, 0);
    var r4: i32 = ew_minimumnum_i32(i, i);
    var r5: f32 = ew_minimumnum_f32(fv[0], 0.0);
    var r6: c_uint = ew_minimumnum_c_uint(uv[0], (iv[0]) as c_uint);
    var r7: f32 = ew_minimumnum_f32(fv[0], (dv[0]) as f32);
    var r8: f32 = ew_minimumnum_f32(f, d as f32);
    var r9: f32 = ew_minimumnum_f32(fv[0], fv[0]);
    var r10: i32 = ew_minimumnum_i32(iv[0], iv[0]);
    var r11: i32 = ew_minimumnum_i32(i, i);
    var r12: i32 = ew_minimumnum_i32(0, 0);
    var r13: i32 = ew_minimumnum_i32(0, 0);
    return 0;
}

fn test_builtin_elementwise_bitreverse(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: i32 = ew_bitreverse_i32(i);
    var r1: i32 = ew_bitreverse_i32(0);
    var r2: f32 = ew_bitreverse_f32(f);
    var r3: f32 = ew_bitreverse_f32(f);
    var r4: f64 = ew_bitreverse_f64(d);
    var r5: f32 = ew_bitreverse_f32(v[0]);
    return 0;
}

fn test_builtin_elementwise_ceil(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_ceil_f32(f);
    var r1: i32 = ew_ceil_i32(0);
    var r2: i32 = ew_ceil_i32(i);
    var r3: f32 = ew_ceil_f32(f);
    var r4: c_uint = ew_ceil_c_uint(u);
    var r5: c_uint = ew_ceil_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_acos(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_acos_f32(f);
    var r1: i32 = ew_acos_i32(0);
    var r2: i32 = ew_acos_i32(i);
    var r3: f32 = ew_acos_f32(f);
    var r4: c_uint = ew_acos_c_uint(u);
    var r5: c_uint = ew_acos_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_cos(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_cos_f32(f);
    var r1: i32 = ew_cos_i32(0);
    var r2: i32 = ew_cos_i32(i);
    var r3: f32 = ew_cos_f32(f);
    var r4: c_uint = ew_cos_c_uint(u);
    var r5: c_uint = ew_cos_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_cosh(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_cosh_f32(f);
    var r1: i32 = ew_cosh_i32(0);
    var r2: i32 = ew_cosh_i32(i);
    var r3: f32 = ew_cosh_f32(f);
    var r4: c_uint = ew_cosh_c_uint(u);
    var r5: c_uint = ew_cosh_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_exp(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_exp_f32(f);
    var r1: i32 = ew_exp_i32(0);
    var r2: i32 = ew_exp_i32(i);
    var r3: f32 = ew_exp_f32(f);
    var r4: c_uint = ew_exp_c_uint(u);
    var r5: c_uint = ew_exp_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_exp2(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_exp2_f32(f);
    var r1: i32 = ew_exp2_i32(0);
    var r2: i32 = ew_exp2_i32(i);
    var r3: f32 = ew_exp2_f32(f);
    var r4: c_uint = ew_exp2_c_uint(u);
    var r5: c_uint = ew_exp2_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_exp10(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_exp10_f32(f);
    var r1: i32 = ew_exp10_i32(0);
    var r2: i32 = ew_exp10_i32(i);
    var r3: f32 = ew_exp10_f32(f);
    var r4: c_uint = ew_exp10_c_uint(u);
    var r5: c_uint = ew_exp10_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_ldexp(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_ldexp_f32(f, 0.0);
    var r1: i32 = ew_ldexp_i32(0, 0);
    var r2: f32 = ew_ldexp_f32(f, 0.0);
    var r3: f32 = ew_ldexp_f32(f, 0.0);
    var r4: i32 = ew_ldexp_i32(i, i);
    var r5: f32 = ew_ldexp_f32(f, f);
    var r6: f32 = ew_ldexp_f32(v[0], 0.0);
    var r7: f32 = ew_ldexp_f32(v[0], 0.0);
    var r8: f32 = ew_ldexp_f32(f, 0.0);
    var r9: c_uint = ew_ldexp_c_uint(u, i as c_uint);
    var r10: c_uint = ew_ldexp_c_uint(uv[0], i as c_uint);
    return 0;
}

fn test_builtin_elementwise_floor(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_floor_f32(f);
    var r1: i32 = ew_floor_i32(0);
    var r2: i32 = ew_floor_i32(i);
    var r3: f32 = ew_floor_f32(f);
    var r4: c_uint = ew_floor_c_uint(u);
    var r5: c_uint = ew_floor_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_log(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_log_f32(f);
    var r1: i32 = ew_log_i32(0);
    var r2: i32 = ew_log_i32(i);
    var r3: f32 = ew_log_f32(f);
    var r4: c_uint = ew_log_c_uint(u);
    var r5: c_uint = ew_log_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_log10(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_log10_f32(f);
    var r1: i32 = ew_log10_i32(0);
    var r2: i32 = ew_log10_i32(i);
    var r3: f32 = ew_log10_f32(f);
    var r4: c_uint = ew_log10_c_uint(u);
    var r5: c_uint = ew_log10_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_log2(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_log2_f32(f);
    var r1: i32 = ew_log2_i32(0);
    var r2: i32 = ew_log2_i32(i);
    var r3: f32 = ew_log2_f32(f);
    var r4: c_uint = ew_log2_c_uint(u);
    var r5: c_uint = ew_log2_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_popcount(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: i32 = ew_popcount_i32(i);
    var r1: i32 = ew_popcount_i32(0);
    var r2: f32 = ew_popcount_f32(f);
    var r3: f32 = ew_popcount_f32(f);
    var r4: f64 = ew_popcount_f64(d);
    var r5: f32 = ew_popcount_f32(v[0]);
    var r6: i32 = ew_popcount_i32(iv[0]);
    var r7: i32 = ew_popcount_i32(0);
    var r8: i32 = ew_popcount_i32(iv[0]);
    var r9: i32 = ew_popcount_i32(0);
    return 0;
}

fn test_builtin_elementwise_fmod(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_fmod_i32(p, 0);
    var r1: i32 = ew_fmod_i32(i, i);
    var r2: i32 = ew_fmod_i32(i, 0);
    var r3: i32 = ew_fmod_i32(0, 0);
    var r4: i32 = ew_fmod_i32(i, i);
    var r5: f32 = ew_fmod_f32(v[0], 0.0);
    var r6: c_uint = ew_fmod_c_uint(uv[0], (iv[0]) as c_uint);
    var r7: f64 = ew_fmod_f64(d, (v[0]) as f64);
    return 0;
}

fn test_builtin_elementwise_pow(i: i32, s: c_short, d: f64, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    var r0: i32 = ew_pow_i32(p, 0);
    var r1: i32 = ew_pow_i32(i, i);
    var r2: i32 = ew_pow_i32(i, 0);
    var r3: i32 = ew_pow_i32(0, 0);
    var r4: i32 = ew_pow_i32(i, i);
    var r5: f32 = ew_pow_f32(v[0], 0.0);
    var r6: c_uint = ew_pow_c_uint(uv[0], (iv[0]) as c_uint);
    return 0;
}

fn test_builtin_elementwise_roundeven(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_roundeven_f32(f);
    var r1: i32 = ew_roundeven_i32(0);
    var r2: i32 = ew_roundeven_i32(i);
    var r3: f32 = ew_roundeven_f32(f);
    var r4: c_uint = ew_roundeven_c_uint(u);
    var r5: c_uint = ew_roundeven_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_round(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_round_f32(f);
    var r1: i32 = ew_round_i32(0);
    var r2: i32 = ew_round_i32(i);
    var r3: f32 = ew_round_f32(f);
    var r4: c_uint = ew_round_c_uint(u);
    var r5: c_uint = ew_round_c_uint(uv[0]);
    var r6: i32 = ew_round_i32(0);
    return 0;
}

fn test_builtin_elementwise_rint(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_rint_f32(f);
    var r1: i32 = ew_rint_i32(0);
    var r2: i32 = ew_rint_i32(i);
    var r3: f32 = ew_rint_f32(f);
    var r4: c_uint = ew_rint_c_uint(u);
    var r5: c_uint = ew_rint_c_uint(uv[0]);
    var r6: i32 = ew_rint_i32(0);
    return 0;
}

fn test_builtin_elementwise_nearbyint(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_nearbyint_f32(f);
    var r1: i32 = ew_nearbyint_i32(0);
    var r2: i32 = ew_nearbyint_i32(i);
    var r3: f32 = ew_nearbyint_f32(f);
    var r4: c_uint = ew_nearbyint_c_uint(u);
    var r5: c_uint = ew_nearbyint_c_uint(uv[0]);
    var r6: i32 = ew_nearbyint_i32(0);
    return 0;
}

fn test_builtin_elementwise_asin(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_asin_f32(f);
    var r1: i32 = ew_asin_i32(0);
    var r2: i32 = ew_asin_i32(i);
    var r3: f32 = ew_asin_f32(f);
    var r4: c_uint = ew_asin_c_uint(u);
    var r5: c_uint = ew_asin_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_sin(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_sin_f32(f);
    var r1: i32 = ew_sin_i32(0);
    var r2: i32 = ew_sin_i32(i);
    var r3: f32 = ew_sin_f32(f);
    var r4: c_uint = ew_sin_c_uint(u);
    var r5: c_uint = ew_sin_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_sinh(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_sinh_f32(f);
    var r1: i32 = ew_sinh_i32(0);
    var r2: i32 = ew_sinh_i32(i);
    var r3: f32 = ew_sinh_f32(f);
    var r4: c_uint = ew_sinh_c_uint(u);
    var r5: c_uint = ew_sinh_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_sqrt(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_sqrt_f32(f);
    var r1: i32 = ew_sqrt_i32(0);
    var r2: i32 = ew_sqrt_i32(i);
    var r3: f32 = ew_sqrt_f32(f);
    var r4: c_uint = ew_sqrt_c_uint(u);
    var r5: c_uint = ew_sqrt_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_atan(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_atan_f32(f);
    var r1: i32 = ew_atan_i32(0);
    var r2: i32 = ew_atan_i32(i);
    var r3: f32 = ew_atan_f32(f);
    var r4: c_uint = ew_atan_c_uint(u);
    var r5: c_uint = ew_atan_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_atan2(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_atan2_f32(f, f);
    var r1: i32 = ew_atan2_i32(0, 0);
    var r2: f32 = ew_atan2_f32(f, 0.0);
    var r3: i32 = ew_atan2_i32(i, i);
    var r4: f32 = ew_atan2_f32(f, f);
    var r5: c_uint = ew_atan2_c_uint(u, u);
    var r6: c_uint = ew_atan2_c_uint(uv[0], uv[0]);
    return 0;
}

fn test_builtin_elementwise_tan(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_tan_f32(f);
    var r1: i32 = ew_tan_i32(0);
    var r2: i32 = ew_tan_i32(i);
    var r3: f32 = ew_tan_f32(f);
    var r4: c_uint = ew_tan_c_uint(u);
    var r5: c_uint = ew_tan_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_tanh(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_tanh_f32(f);
    var r1: i32 = ew_tanh_i32(0);
    var r2: i32 = ew_tanh_i32(i);
    var r3: f32 = ew_tanh_f32(f);
    var r4: c_uint = ew_tanh_c_uint(u);
    var r5: c_uint = ew_tanh_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_trunc(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_trunc_f32(f);
    var r1: i32 = ew_trunc_i32(0);
    var r2: i32 = ew_trunc_i32(i);
    var r3: f32 = ew_trunc_f32(f);
    var r4: c_uint = ew_trunc_c_uint(u);
    var r5: c_uint = ew_trunc_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_canonicalize(i: i32, f: f32, d: f64, v: [4]f32, iv: [3]i32, u: c_uint, uv: [4]c_uint) -> i32 {
    var r0: f32 = ew_canonicalize_f32(f);
    var r1: i32 = ew_canonicalize_i32(0);
    var r2: i32 = ew_canonicalize_i32(i);
    var r3: f32 = ew_canonicalize_f32(f);
    var r4: c_uint = ew_canonicalize_c_uint(u);
    var r5: c_uint = ew_canonicalize_c_uint(uv[0]);
    return 0;
}

fn test_builtin_elementwise_copysign(i: i32, s: c_short, d: f64, f: f32, v: [4]f32, iv: [3]i32, uv: [3]c_uint, p: i32) -> i32 {
    unsafe {
        var r0: i32 = ew_copysign_i32(p, 0);
        var r1: i32 = ew_copysign_i32(i, i);
        var r2: i32 = ew_copysign_i32(i, 0);
        var r3: i32 = ew_copysign_i32(0, 0);
        var r4: i32 = ew_copysign_i32(i, i);
        var r5: f32 = ew_copysign_f32(v[0], 0.0);
        var r6: c_uint = ew_copysign_c_uint(uv[0], (iv[0]) as c_uint);
        var r7: i32 = ew_copysign_i32(i, s as i32);
        var r8: f32 = ew_copysign_f32(f, 0.0);
        var r9: i32 = ew_copysign_i32(i, 0);
        var r10: i32 = ew_copysign_i32(0, 0);
        var r11: i32 = ew_copysign_i32(0, 0);
        var r12: i32 = ew_copysign_i32(0, 0);
        var r13: f32 = ew_copysign_f32(0.0, f);
        var r14: f32 = ew_copysign_f32(f, 0.0);
        var r15: f32 = ew_copysign_f32(0.0, f);
        var r16: f32 = ew_copysign_f32(f, float_as_one);
        var r17: f32 = ew_copysign_f32(f, float_as_one);
        var r18: i32 = ew_copysign_i32(0, 0);
        var r19: f32 = ew_copysign_f32(f, 0.0);
        var r20: i32 = ew_copysign_i32(0, 0);
        var r21: f32 = ew_copysign_f32(0.0, f);
        var r22: f32 = ew_copysign_f32(f, 0.0);
        var r23: f32 = ew_copysign_f32(0.0, f);
        var r24: f32 = ew_copysign_f32(f, 0.0);
        var r25: i32 = ew_copysign_i32(0, 0);
        var r26: i32 = ew_copysign_i32(0, 0);
        var r27: i32 = ew_copysign_i32(0, 0);
        var r28: i32 = ew_copysign_i32(0, 0);
        var r29: i32 = ew_copysign_i32(0, 0);
        return 0;
    }
}

fn test_builtin_elementwise_fma(pi32: i32, v2i32: [2]i32, pi16: c_short, pf64: f64, v2f64: [2]f64, v3f64: [2]f64, pf32: f32, v2f32: [2]f32, v3f32: f32, v4f32: [4]f32, c_v4f32: [4]f32, v3i32: [3]i32, ptr: i32) -> i32 {
    var r0: i32 = ew_fma_i32(0, 0, 0);
    var r1: i32 = ew_fma_i32(0, 0, 0);
    var r2: i32 = ew_fma_i32(0, 0, 0);
    var r3: i32 = ew_fma_i32(0, 0, 0);
    var r4: i32 = ew_fma_i32(0, 0, 0);
    var r5: i32 = ew_fma_i32(0, 0, 0);
    var r6: i32 = ew_fma_i32(0, 0, 0);
    var r7: i32 = ew_fma_i32(0, 0, 0);
    var r8: i32 = ew_fma_i32(0, 0, 0);
    var r9: i32 = ew_fma_i32(0, 0, 0);
    var r10: i32 = ew_fma_i32(0, 0, 0);
    var r11: f32 = ew_fma_f32(v2f32[0], 0.0, 0.0);
    var r12: f32 = ew_fma_f32(v2f32[0], (v2f64[0]) as f32, 0.0);
    var r13: f32 = ew_fma_f32(v2f32[0], 0.0, (v2f64[0]) as f32);
    var r14: f32 = ew_fma_f32(0.0, v2f32[0], (v2f64[0]) as f32);
    var r15: f64 = ew_fma_f64(0.0, v2f64[0], v2f64[0]);
    var r16: i32 = ew_fma_i32(0, 0, 0);
    var r17: i32 = ew_fma_i32(v2i32[0], v2i32[0], v2i32[0]);
    var r18: i32 = ew_fma_i32(0, 0, 0);
    var r19: i32 = ew_fma_i32(0, 0, 0);
    var r20: i32 = ew_fma_i32(0, 0, 0);
    var r21: i32 = ew_fma_i32(0, 0, 0);
    var r22: i32 = ew_fma_i32(0, 0, 0);
    var r23: i32 = ew_fma_i32(0, 0, 0);
    return 0;
}

fn test_builtin_elementwise_fsh(pi32: i32, v2i32: [2]i32, pi16: c_short, v3i32: [3]i32, pf64: f64, pf32: f32, v2f32: [2]f32) -> i32 {
    var r0: i32 = ew_fshl_i32(0, 0, 0);
    var r1: i32 = ew_fshr_i32(0, 0, 0);
    var r2: i32 = ew_fshl_i32(0, 0, 0);
    var r3: i32 = ew_fshr_i32(0, 0, 0);
    var r4: i32 = ew_fshl_i32(0, 0, 0);
    var r5: i32 = ew_fshr_i32(0, 0, 0);
    var r6: i32 = ew_fshl_i32(0, 0, 0);
    var r7: i32 = ew_fshr_i32(0, 0, 0);
    var r8: i32 = ew_fshl_i32(v2i32[0], v2i32[0], 0);
    var r9: i32 = ew_fshr_i32(v2i32[0], v2i32[0], v3i32[0]);
    var r10: i32 = ew_fshl_i32(v3i32[0], v3i32[0], v2i32[0]);
    return 0;
}

fn test_builtin_elementwise_clzg(pi32: i32, v2i32: [2]i32, pi16: c_short, pf64: f64, v2f64: [2]f64) -> i32 {
    var r0: i32 = ew_clzg_i32(0, 0);
    var r1: i32 = ew_clzg_i32(0, 0);
    var r2: i32 = ew_clzg_i32(v2i32[0], 0);
    var r3: i32 = ew_clzg_i32(v2i32[0], 0);
    var r4: i32 = ew_clzg_i32(0, 0);
    var r5: i32 = ew_clzg_i32(v2i32[0], v2i32[0]);
    return 0;
}

fn test_builtin_elementwise_ctzg(pi32: i32, v2i32: [2]i32, pi16: c_short, pf64: f64, v2f64: [2]f64) -> i32 {
    var r0: i32 = ew_ctzg_i32(0, 0);
    var r1: i32 = ew_ctzg_i32(0, 0);
    var r2: i32 = ew_ctzg_i32(v2i32[0], 0);
    var r3: i32 = ew_ctzg_i32(v2i32[0], 0);
    var r4: i32 = ew_ctzg_i32(0, 0);
    var r5: i32 = ew_ctzg_i32(v2i32[0], v2i32[0]);
    return 0;
}

fn foo(a: float3, hi: SFloat3) -> i32 { return 0; }

fn baz(a: float3, hi: SFloat3) -> i32 { return 0; }

fn qux(x: float4, y: float4, z: float4) -> i32 { return 0; }

fn quux(x: float4, y: float4) -> i32 { return 0; }

fn main() -> i32 {
    var m_test_builtin_elementwise_abs: i32 = test_builtin_elementwise_abs(0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_add_sat: i32 = test_builtin_elementwise_add_sat(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_sub_sat: i32 = test_builtin_elementwise_sub_sat(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_clmul: i32 = test_builtin_elementwise_clmul(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0, [0, 0, 0, 0], 0);
    var m_test_builtin_elementwise_pext: i32 = test_builtin_elementwise_pext(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0, [0, 0, 0, 0], 0);
    var m_test_builtin_elementwise_pdep: i32 = test_builtin_elementwise_pdep(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0, [0, 0, 0, 0], 0);
    var m_test_builtin_elementwise_max: i32 = test_builtin_elementwise_max(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_min: i32 = test_builtin_elementwise_min(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_maximum: i32 = test_builtin_elementwise_maximum(0, 0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_minimum: i32 = test_builtin_elementwise_minimum(0, 0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_maximumnum: i32 = test_builtin_elementwise_maximumnum(0, 0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_minimumnum: i32 = test_builtin_elementwise_minimumnum(0, 0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_bitreverse: i32 = test_builtin_elementwise_bitreverse(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_ceil: i32 = test_builtin_elementwise_ceil(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_acos: i32 = test_builtin_elementwise_acos(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_cos: i32 = test_builtin_elementwise_cos(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_cosh: i32 = test_builtin_elementwise_cosh(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_exp: i32 = test_builtin_elementwise_exp(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_exp2: i32 = test_builtin_elementwise_exp2(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_exp10: i32 = test_builtin_elementwise_exp10(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_ldexp: i32 = test_builtin_elementwise_ldexp(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_floor: i32 = test_builtin_elementwise_floor(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_log: i32 = test_builtin_elementwise_log(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_log10: i32 = test_builtin_elementwise_log10(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_log2: i32 = test_builtin_elementwise_log2(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_popcount: i32 = test_builtin_elementwise_popcount(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_fmod: i32 = test_builtin_elementwise_fmod(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_pow: i32 = test_builtin_elementwise_pow(0, 0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_roundeven: i32 = test_builtin_elementwise_roundeven(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_round: i32 = test_builtin_elementwise_round(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_rint: i32 = test_builtin_elementwise_rint(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_nearbyint: i32 = test_builtin_elementwise_nearbyint(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_asin: i32 = test_builtin_elementwise_asin(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_sin: i32 = test_builtin_elementwise_sin(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_sinh: i32 = test_builtin_elementwise_sinh(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_sqrt: i32 = test_builtin_elementwise_sqrt(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_atan: i32 = test_builtin_elementwise_atan(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_atan2: i32 = test_builtin_elementwise_atan2(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_tan: i32 = test_builtin_elementwise_tan(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_tanh: i32 = test_builtin_elementwise_tanh(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_trunc: i32 = test_builtin_elementwise_trunc(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_canonicalize: i32 = test_builtin_elementwise_canonicalize(0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0, [0, 0, 0, 0]);
    var m_test_builtin_elementwise_copysign: i32 = test_builtin_elementwise_copysign(0, 0, 0.0, 0.0, [0.0, 0.0, 0.0, 0.0], [0, 0, 0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_fma: i32 = test_builtin_elementwise_fma(0, [0, 0], 0, 0.0, [0.0, 0.0], [0.0, 0.0], 0.0, [0.0, 0.0], 0.0, [0.0, 0.0, 0.0, 0.0], [0.0, 0.0, 0.0, 0.0], [0, 0, 0], 0);
    var m_test_builtin_elementwise_fsh: i32 = test_builtin_elementwise_fsh(0, [0, 0], 0, [0, 0, 0], 0.0, 0.0, [0.0, 0.0]);
    var m_test_builtin_elementwise_clzg: i32 = test_builtin_elementwise_clzg(0, [0, 0], 0, 0.0, [0.0, 0.0]);
    var m_test_builtin_elementwise_ctzg: i32 = test_builtin_elementwise_ctzg(0, [0, 0], 0, 0.0, [0.0, 0.0]);
    return 0;
}
