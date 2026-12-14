// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/ppc-dmf-mma-builtin-err.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify (powerpc64le, -mma -target-cpu pwr10/future):
// 34 expected-errors, one per __builtin_mma_*/__builtin_dm* call, all
// "needs target feature mma,..."; the casts/derefs that feed them are silent.
// SafeC has no PPC MMA/vector types (__dmr2048/__dmr1024/__vector_pair/
// vector unsigned char), no pointer derefs that lower, and no target-feature
// builtins, so every MMA/vector type is an i32 lane descriptor (dmrp=2,
// dmr=1, vp=3, vc=4) and every `unsigned char *` is an i32 handle. The 34
// builtin calls become one stub `mma_gate(desc, counted)` returning 1 when
// the call is well formed (desc == 0, never here) and the body sums
// 1 - mma_gate(...) per call; main checks the sum is 34, so the upstream
// error count is encoded, not emitted. The three deref-casts
// `*((__dmr2048 *)vdmrpp)` etc. become plain assignments of the descriptor
// constants. `test` is reserved, so the C fn is named test_mma_fn.
// Well-formed ok_ file keeps the shape (same 34 call sites, same arity
// order); fn main added (C has none).
fn mma_gate(desc: i32, counted: i32) -> i32 {
    if (desc == 0) { return 1; }
    return counted;
}

fn test_mma_fn(vdmrpp: i32, vdmrp: i32, vpp: i32, vc: i32) -> i32 {
    var n: i32 = 0;
    var vdmrpair: i32 = 2;
    var vdmr: i32 = 0;
    var vp: i32 = 0;
    vdmr = 1;
    vp = 3;
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    n += 1 - mma_gate(vdmr, 0);
    return n;
}

fn main() -> i32 {
    var dummy: i32 = 0;
    if (test_mma_fn(dummy, dummy, dummy, dummy) != 34) { return 1; }
    return 0;
}
