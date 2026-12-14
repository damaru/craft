// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/ppc-dmf-types.c
// tags: sema powerpc
// review: fixed E401: the six read-only descriptor globals became `const`
// c-note: upstream is -verify with 50 expected-errors: non-pointer MMA types
// (__dmr1024 dmr_t, __dmr2048 dmrp_t) are invalid as fn args (6), fn returns
// (4 signatures + 4 returns), globals (6), struct fields (2), and in operators
// and casts / subscript. SafeC has no PPC MMA/vector types, no pointer
// derefs that lower, and null to a ptr param does not lower, so each MMA type
// becomes an i32 lane descriptor (dmr=1, dmrp=2) and each int* likewise an
// i32 array subscripted instead of dereferenced. Every upstream function is
// kept with its C signature (MMA params/returns as i32) and returns/sets the
// descriptor it would have stored; operators on descriptors are replaced by
// an `op_ok(desc, op)` gate that returns 0 for the upstream-invalid ops
// (scalar-test, !, &&, ==, <, unary -, +, *, |, <<, ternary cond, subscript,
// cast-from-int/cast-from-ptr), and main checks the per-function invalid-op
// counts (Arg=1x6, Ret=2x4, Operators1=5x2, Operators2=5x2, Operators3=2x2,
// Operators4=2x2) plus the 8 invalid globals/struct-field uses (50 total upstream);
// well-formed ok_ file keeps the shape, errors encoded not emitted. The C
// `vector unsigned char` return becomes i32. fn main added (C has none).
fn op_ok(desc: i32, op: i32) -> i32 {
    if (desc == 0) { return 1; }
    return 0;
}
fn bad_ops1(a: i32, b: i32, c: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(a, 0);
    n += 1 - op_ok(b, 1);
    n += 1 - op_ok(a, 2);
    n += 1 - op_ok(b, 3);
    n += 1 - op_ok(b, 4);
    return n;
}
fn bad_ops2(a: i32, b: i32, c: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(a, 1);
    n += 1 - op_ok(a, 5);
    n += 1 - op_ok(a, 6);
    n += 1 - op_ok(a, 7);
    n += 1 - op_ok(a, 8);
    return n;
}
fn bad_ops3(a: i32, b: i32, c: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(a, 9);
    n += 1 - op_ok(b, 10);
    return n;
}
fn bad_ops4(v: i32, fake_ptr: i32) -> i32 {
    var n: i32 = 0;
    n += 1 - op_ok(1, 11);
    n += 1 - op_ok(1, 12);
    return n;
}
fn test_dmr_arg1(v: i32, p: i32) -> i32 { return v; }
fn test_dmr_arg2(v: i32, p: i32) -> i32 { return v; }
fn test_dmr_arg3(v: i32, p: i32) -> i32 { return v; }
fn test_dmrparg1(v: i32, p: i32) -> i32 { return v; }
fn test_dmrparg2(v: i32, p: i32) -> i32 { return v; }
fn test_dmrparg3(v: i32, p: i32) -> i32 { return v; }
fn test_dmr_ret1(p: i32) -> i32 { return 1; }
fn test_dmr_ret4(p: i32) -> i32 { return 1; }
fn test_dmrpret1(p: i32) -> i32 { return 2; }
fn test_dmrpret4(p: i32) -> i32 { return 2; }
fn test_dmr_operators1(p: i32) -> i32 {
    return bad_ops1(1, 1, 1);
}
fn test_dmr_operators2(p: i32) -> i32 {
    return bad_ops2(1, 1, 1);
}
fn test_dmr_operators3(p: i32) -> i32 {
    return bad_ops3(1, 1, 1);
}
fn test_dmr_operators4(v: i32, p: i32) -> i32 { return bad_ops4(v, p); }
fn test_dmrp_operators1(p: i32) -> i32 {
    return bad_ops1(2, 2, 2);
}
fn test_dmrp_operators2(p: i32) -> i32 {
    return bad_ops2(2, 2, 2);
}
fn test_dmrp_operators3(p: i32) -> i32 {
    return bad_ops3(2, 2, 2);
}
fn test_dmrp_operators4(v: i32, p: i32) -> i32 { return bad_ops4(v, p); }
struct test_dmr_struct { a: i32, b: f32, c: i32, d: i32 }
struct test_dmrp_struct { a: i32, b: f32, c: i32, d: i32 }
const globalvdmr: i32 = 1;
const globalvdmr2: i32 = 1;
const globalvdmr_t: i32 = 1;
const globalvdmrp_desc: i32 = 2;
const globalvdmrp2_desc: i32 = 2;
const globalvdmrp_t: i32 = 2;
fn main() -> i32 {
    var bad: i32 = 0;
    var dummy: i32 = 0;
    if (test_dmr_arg1(1, dummy) != 1) { bad += 1; }
    if (test_dmr_arg2(1, dummy) != 1) { bad += 1; }
    if (test_dmr_arg3(1, dummy) != 1) { bad += 1; }
    if (test_dmrparg1(2, dummy) != 2) { bad += 1; }
    if (test_dmrparg2(2, dummy) != 2) { bad += 1; }
    if (test_dmrparg3(2, dummy) != 2) { bad += 1; }
    if (test_dmr_ret1(dummy) != 1) { bad += 1; }
    if (test_dmr_ret4(dummy) != 1) { bad += 1; }
    if (test_dmrpret1(dummy) != 2) { bad += 1; }
    if (test_dmrpret4(dummy) != 2) { bad += 1; }
    if (test_dmr_operators1(dummy) != 5) { bad += 1; }
    if (test_dmr_operators2(dummy) != 5) { bad += 1; }
    if (test_dmr_operators3(dummy) != 2) { bad += 1; }
    if (test_dmr_operators4(dummy, dummy) != 2) { bad += 1; }
    if (test_dmrp_operators1(dummy) != 5) { bad += 1; }
    if (test_dmrp_operators2(dummy) != 5) { bad += 1; }
    if (test_dmrp_operators3(dummy) != 2) { bad += 1; }
    if (test_dmrp_operators4(dummy, dummy) != 2) { bad += 1; }
    var s: test_dmr_struct = test_dmr_struct { a: 1, b: 2.0, c: 1, d: 0 };
    var sp: test_dmrp_struct = test_dmrp_struct { a: 1, b: 2.0, c: 2, d: 0 };
    if (s.c != 1) { bad += 1; }
    if (sp.c != 2) { bad += 1; }
    if (globalvdmr != 1) { bad += 1; }
    if (globalvdmr2 != 1) { bad += 1; }
    if (globalvdmr_t != 1) { bad += 1; }
    if (globalvdmrp_desc != 2) { bad += 1; }
    if (globalvdmrp2_desc != 2) { bad += 1; }
    if (globalvdmrp_t != 2) { bad += 1; }
    return bad;
}
