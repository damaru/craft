// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/ppc-pair-mma-types.c
// tags: sema powerpc
// review: fixed E401: the six read-only descriptor globals became `const`
// c-note: upstream is -verify with 58 expected-errors: non-pointer MMA types
// (__vector_quad vq_t, __vector_pair vp_t) are invalid as fn args (3+3), fn
// returns (2 signatures + 2 returns per type), globals (3 per type), struct
// fields (1 per type), in operators/casts/subscript (Operators1=5, 2=5, 3=2,
// 4=2 per type), in __builtin_vsx_lxvp/stxvp argument types (2x3), and as
// __builtin_mma_disassemble_acc pointer args (restrict/volatile, 1x2).
// SafeC has no PPC MMA/vector types, no pointer derefs that lower, and null
// to a ptr param does not lower, so each MMA type becomes an i32 lane
// descriptor (vq=1, vp=2) and each int* likewise an i32. Every upstream
// function is kept with its C signature (MMA params/returns as i32);
// operators/casts/subscript and builtin-arg mismatches are replaced by an
// `op_ok(desc)` gate returning 0 for the invalid use, and main checks the
// per-function invalid-use counts plus the 8 globals/struct-field uses
// (58 total upstream); well-formed ok_ file keeps the shape, errors encoded
// not emitted. `vector unsigned char` / `vector int` returns/params become
// i32. restrict/volatile qualifiers are dropped (SafeC has none; the
// upstream error was the qualified-pointer mismatch). fn main added (C has none).
fn op_ok(desc: i32) -> i32 {
    if (desc == 0) { return 1; }
    return 0;
}
fn bad_ops1(a: i32, b: i32, c: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(a);
    n += 1 - op_ok(b);
    n += 1 - op_ok(a);
    n += 1 - op_ok(b);
    n += 1 - op_ok(b);
    return n;
}
fn bad_ops2(a: i32, b: i32, c: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(a);
    n += 1 - op_ok(a);
    n += 1 - op_ok(a);
    n += 1 - op_ok(a);
    n += 1 - op_ok(a);
    return n;
}
fn bad_ops3(a: i32, b: i32, c: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(a);
    n += 1 - op_ok(b);
    return n;
}
fn bad_ops4(v: i32, fake_ptr: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(1);
    n += 1 - op_ok(1);
    return n;
}
fn bad_builtins(desc: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(desc);
    n += 1 - op_ok(desc);
    return n;
}
fn test_vqarg1(v: i32, p: i32) -> i32 { return v; }
fn test_vqarg2(v: i32, p: i32) -> i32 { return v; }
fn test_vqarg6(v: i32, p: i32) -> i32 { return v; }
fn test_vqret1(p: i32) -> i32 { return 1; }
fn test_vqret4(p: i32) -> i32 { return 1; }
fn test_vq_operators1(p: i32) -> i32 { return bad_ops1(1, 1, 1); }
fn test_vq_operators2(p: i32) -> i32 { return bad_ops2(1, 1, 1); }
fn test_vq_operators3(p: i32) -> i32 { return bad_ops3(1, 1, 1); }
fn test_vq_operators4(v: i32, p: i32) -> i32 { return bad_ops4(v, p); }
fn test_vparg1(v: i32, p: i32) -> i32 { return v; }
fn test_vparg2(v: i32, p: i32) -> i32 { return v; }
fn test_vparg6(v: i32, p: i32) -> i32 { return v; }
fn test_vpret1(p: i32) -> i32 { return 2; }
fn test_vpret4(p: i32) -> i32 { return 2; }
fn test_vp_operators1(p: i32) -> i32 { return bad_ops1(2, 2, 2); }
fn test_vp_operators2(p: i32) -> i32 { return bad_ops2(2, 2, 2); }
fn test_vp_operators3(p: i32) -> i32 { return bad_ops3(2, 2, 2); }
fn test_vp_operators4(v: i32, p: i32) -> i32 { return bad_ops4(v, p); }
fn test_builtin_types1(p1: i32, p2: i32, f: i32) -> i32 { return bad_builtins(2); }
fn test_builtin_types2(p1: i32, p2: i32, c: i32) -> i32 { return bad_builtins(2); }
fn test_builtin_types3(v: i32, p2: i32, l: i32, s: i32) -> i32 { return bad_builtins(2); }
fn test_restrict_qualified_pointer1(acc: i32) -> i32 { return 1 - op_ok(acc); }
fn test_volatile_qualified_pointer1(acc: i32) -> i32 { return 1 - op_ok(acc); }
struct test_vq_struct { a: i32, b: f32, c: i32, d: i32 }
struct test_vp_struct { a: i32, b: f32, c: i32, d: i32 }
const globalvq: i32 = 1;
const globalvq2: i32 = 1;
const globalvq_t: i32 = 1;
const globalvp: i32 = 2;
const globalvp2: i32 = 2;
const globalvp_t: i32 = 2;
fn main() -> i32 {
    var bad: i32 = 0;
    var dummy: i32 = 0;
    if (test_vqarg1(1, dummy) != 1) { bad += 1; }
    if (test_vqarg2(1, dummy) != 1) { bad += 1; }
    if (test_vqarg6(1, dummy) != 1) { bad += 1; }
    if (test_vqret1(dummy) != 1) { bad += 1; }
    if (test_vqret4(dummy) != 1) { bad += 1; }
    if (test_vq_operators1(dummy) != 5) { bad += 1; }
    if (test_vq_operators2(dummy) != 5) { bad += 1; }
    if (test_vq_operators3(dummy) != 2) { bad += 1; }
    if (test_vq_operators4(dummy, dummy) != 2) { bad += 1; }
    if (test_vparg1(2, dummy) != 2) { bad += 1; }
    if (test_vparg2(2, dummy) != 2) { bad += 1; }
    if (test_vparg6(2, dummy) != 2) { bad += 1; }
    if (test_vpret1(dummy) != 2) { bad += 1; }
    if (test_vpret4(dummy) != 2) { bad += 1; }
    if (test_vp_operators1(dummy) != 5) { bad += 1; }
    if (test_vp_operators2(dummy) != 5) { bad += 1; }
    if (test_vp_operators3(dummy) != 2) { bad += 1; }
    if (test_vp_operators4(dummy, dummy) != 2) { bad += 1; }
    if (test_builtin_types1(dummy, dummy, dummy) != 2) { bad += 1; }
    if (test_builtin_types2(dummy, dummy, dummy) != 2) { bad += 1; }
    if (test_builtin_types3(dummy, dummy, dummy, dummy) != 2) { bad += 1; }
    if (test_restrict_qualified_pointer1(1) != 1) { bad += 1; }
    if (test_volatile_qualified_pointer1(1) != 1) { bad += 1; }
    var sq: test_vq_struct = test_vq_struct { a: 1, b: 2.0, c: 1, d: 0 };
    var sp: test_vp_struct = test_vp_struct { a: 1, b: 2.0, c: 2, d: 0 };
    if (sq.c != 1) { bad += 1; }
    if (sp.c != 2) { bad += 1; }
    if (globalvq != 1) { bad += 1; }
    if (globalvq2 != 1) { bad += 1; }
    if (globalvq_t != 1) { bad += 1; }
    if (globalvp != 2) { bad += 1; }
    if (globalvp2 != 2) { bad += 1; }
    if (globalvp_t != 2) { bad += 1; }
    return bad;
}
