// source: refs/rust/src/llvm-project/clang/test/Sema/arm_acle.c
// tags: sema arm
// review: fixed pass the parameter through to each stand-in intrinsic
// c-note: upstream (`-fsyntax-only -verify`, armv8/cortex-a57) expects an
// error at each of the seven calls below: __dmb/__dsb/__isb/__dbg and the
// second __ssat/__usat argument and __pldx's first argument must be a
// compile-time constant, but the C test passes a parameter. SafeC has no
// ACLE intrinsics and no const-required intrinsic arguments, so each
// intrinsic is a stand-in fn with the same name, arity and argument order,
// and every wrapper keeps its C signature and its call verbatim (with the
// parameter in the position upstream rejects), so the file checks clean as
// an ok_ test and the only thing dropped is the upstream diagnostic itself.
// int32_t is c_int (i32), so mixing it with a literal needs no cast. A
// literal `0 as c_uint` is E314, so the zero barrier option main passes is
// produced by zero_u(). main is added for the run-mode area (the C test has
// none, being -fsyntax-only); #include <arm_acle.h> is dropped.
fn zero_u() -> c_uint { var z: c_uint = 0; return z; }
type int32_t = i32;


fn __dmb(t: c_uint) -> void { }
fn __dsb(t: c_uint) -> void { }
fn __isb(t: c_uint) -> void { }
fn __ssat(x: int32_t, n: int32_t) -> int32_t { return x; }
fn __usat(x: int32_t, n: int32_t) -> int32_t { return x; }
fn __pldx(p: int32_t, r: int32_t, rm: int32_t, s: int32_t) -> void { }
fn __dbg(t: c_uint) -> void { }

fn test_dmb_const_diag(t: c_uint) -> void {
    __dmb(t);
}
fn test_dsb_const_diag(t: c_uint) -> void {
    __dsb(t);
}
fn test_isb_const_diag(t: c_uint) -> void {
    __isb(t);
}
fn test_ssat_const_diag(t: int32_t, v: int32_t) -> int32_t {
    return __ssat(t, v);
}
fn test_usat_const_diag(t: int32_t, v: int32_t) -> int32_t {
    return __usat(t, v);
}
fn test_pldx_const_diag(i: int32_t) -> void {
    __pldx(i, 0, 0, 0);
}
fn test_dbg_const_diag(t: c_uint) -> void {
    __dbg(t);
}

fn main() -> i32 {
    test_dmb_const_diag(zero_u());
    test_dsb_const_diag(zero_u());
    test_isb_const_diag(zero_u());
    if (test_ssat_const_diag(7, 1) != 7) { return 1; }
    if (test_usat_const_diag(7, 1) != 7) { return 1; }
    test_pldx_const_diag(0);
    test_dbg_const_diag(zero_u());
    return 0;
}
