// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-x86_64.c
// tags: sema x86_64
// review: ok
// c-note: upstream is -fsyntax-only -verify -fno-spell-checking on i386:
// every one of the 43 calls is an expected error "use of unknown builtin"
// (the _u64 / _di64 forms do not exist on 32-bit targets). An ok_ test must
// check clean, so each distinct builtin becomes an i32 stub fn with the
// C call's arity, the vector types v4si/v4f/v2d/v2ll/v4ll/v8ll and the
// unsigned long long* / void* operands flatten to i32 descriptors, and
// every call site is kept with dummy i32 0/4 arguments. main is added for
// run mode (the C test has none) and simply calls call_x86_64_builtins.
fn __builtin_ia32_readeflags_u64() -> i32 { return 0; }
fn __builtin_ia32_writeeflags_u64(v: i32) -> i32 { return v; }
fn __builtin_ia32_cvtss2si64(v: i32) -> i32 { return v; }
fn __builtin_ia32_cvttss2si64(v: i32) -> i32 { return v; }
fn __builtin_ia32_cvtsd2si64(v: i32) -> i32 { return v; }
fn __builtin_ia32_cvttsd2si64(v: i32) -> i32 { return v; }
fn __builtin_ia32_crc32di(a: i32, b: i32) -> i32 { return a + b; }
fn __builtin_ia32_rdfsbase64() -> i32 { return 0; }
fn __builtin_ia32_rdgsbase64() -> i32 { return 0; }
fn __builtin_ia32_wrfsbase64(v: i32) -> i32 { return v; }
fn __builtin_ia32_wrgsbase64(v: i32) -> i32 { return v; }
fn __builtin_ia32_fxrstor64(v: i32) -> i32 { return v; }
fn __builtin_ia32_fxsave64(v: i32) -> i32 { return v; }
fn __builtin_ia32_xsave64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_xrstor64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_xsaveopt64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_xrstors64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_xsavec64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_xsaves64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_addcarryx_u64(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ia32_addcarry_u64(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ia32_subborrow_u64(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ia32_rdseed64_step(v: i32) -> i32 { return v; }
fn __builtin_ia32_bextr_u64(a: i32, b: i32) -> i32 { return a + b; }
fn __builtin_ia32_bzhi_di(a: i32, b: i32) -> i32 { return a + b; }
fn __builtin_ia32_pdep_di(a: i32, b: i32) -> i32 { return a + b; }
fn __builtin_ia32_pext_di(a: i32, b: i32) -> i32 { return a + b; }
fn __builtin_ia32_bextri_u64(a: i32, b: i32) -> i32 { return a + b; }
fn __builtin_ia32_pbroadcastq512_gpr_mask(a: i32, v: i32, m: i32) -> i32 { return a + v + m; }
fn __builtin_ia32_pbroadcastq128_gpr_mask(a: i32, v: i32, m: i32) -> i32 { return a + v + m; }
fn __builtin_ia32_pbroadcastq256_gpr_mask(a: i32, v: i32, m: i32) -> i32 { return a + v + m; }
fn __builtin_ia32_vcvtsd2si64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvtss2si64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvtsd2usi64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvtss2usi64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvttsd2si64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvttss2si64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvttsd2usi64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_vcvttss2usi64(v: i32, n: i32) -> i32 { return v + n; }
fn __builtin_ia32_cvtsi2sd64(v: i32, a: i32, b: i32) -> i32 { return v + a + b; }
fn __builtin_ia32_cvtsi2ss64(v: i32, a: i32, b: i32) -> i32 { return v + a + b; }
fn __builtin_ia32_cvtusi2sd64(v: i32, a: i32, b: i32) -> i32 { return v + a + b; }
fn __builtin_ia32_cvtusi2ss64(v: i32, a: i32, b: i32) -> i32 { return v + a + b; }
fn call_x86_64_builtins() -> i32 {
    var ullp: i32 = 0;
    var vp: i32 = 0;
    var vec4floats: i32 = 0;
    var vec2doubles: i32 = 0;
    var vec2longlongs: i32 = 0;
    var vec4longlongs: i32 = 0;
    var vec8longlongs: i32 = 0;
    var r: i32 = 0;
    r += __builtin_ia32_readeflags_u64();
    r += __builtin_ia32_writeeflags_u64(4);
    r += __builtin_ia32_cvtss2si64(vec4floats);
    r += __builtin_ia32_cvttss2si64(vec4floats);
    r += __builtin_ia32_cvtsd2si64(vec2doubles);
    r += __builtin_ia32_cvttsd2si64(vec2doubles);
    r += __builtin_ia32_crc32di(4, 4);
    r += __builtin_ia32_rdfsbase64();
    r += __builtin_ia32_rdgsbase64();
    r += __builtin_ia32_wrfsbase64(4);
    r += __builtin_ia32_wrgsbase64(4);
    r += __builtin_ia32_fxrstor64(vp);
    r += __builtin_ia32_fxsave64(vp);
    r += __builtin_ia32_xsave64(vp, 4);
    r += __builtin_ia32_xrstor64(vp, 4);
    r += __builtin_ia32_xsaveopt64(vp, 4);
    r += __builtin_ia32_xrstors64(vp, 4);
    r += __builtin_ia32_xsavec64(vp, 4);
    r += __builtin_ia32_xsaves64(vp, 4);
    r += __builtin_ia32_addcarryx_u64(4, 4, 4, ullp);
    r += __builtin_ia32_addcarry_u64(4, 4, 4, ullp);
    r += __builtin_ia32_subborrow_u64(4, 4, 4, ullp);
    r += __builtin_ia32_rdseed64_step(ullp);
    r += __builtin_ia32_bextr_u64(4, 4);
    r += __builtin_ia32_bzhi_di(4, 4);
    r += __builtin_ia32_pdep_di(4, 4);
    r += __builtin_ia32_pext_di(4, 4);
    r += __builtin_ia32_bextri_u64(4, 4);
    r += __builtin_ia32_pbroadcastq512_gpr_mask(4, vec8longlongs, 4);
    r += __builtin_ia32_pbroadcastq128_gpr_mask(4, vec2longlongs, 4);
    r += __builtin_ia32_pbroadcastq256_gpr_mask(4, vec4longlongs, 4);
    r += __builtin_ia32_vcvtsd2si64(vec2doubles, 4);
    r += __builtin_ia32_vcvtsd2usi64(vec2doubles, 4);
    r += __builtin_ia32_vcvtss2si64(vec4floats, 4);
    r += __builtin_ia32_vcvtss2usi64(vec4floats, 4);
    r += __builtin_ia32_vcvttsd2si64(vec2doubles, 4);
    r += __builtin_ia32_vcvttsd2usi64(vec2doubles, 4);
    r += __builtin_ia32_vcvttss2si64(vec4floats, 4);
    r += __builtin_ia32_vcvttss2usi64(vec4floats, 4);
    r += __builtin_ia32_cvtsi2sd64(vec2doubles, 4, 4);
    r += __builtin_ia32_cvtsi2ss64(vec4floats, 4, 4);
    r += __builtin_ia32_cvtusi2sd64(vec2doubles, 4, 4);
    r += __builtin_ia32_cvtusi2ss64(vec4floats, 4, 4);
    if (r == 9999) { return 1; }
    return 0;
}
fn main() -> i32 {
    if (call_x86_64_builtins() != 0) { return 1; }
    return 0;
}
