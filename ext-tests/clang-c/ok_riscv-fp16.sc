// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-fp16.c
// tags: sema riscv
// review: ok
// c-note: upstream -verify (riscv32/64, -Wno-strict-prototypes) expects
// errors "parameters cannot have __fp16 type" for f, (*pf), tf, kf (bare
// __fp16 as param, no star) and "function return value cannot have
// __fp16 type" for f1, (*pf1), tf1; the star forms g, pg, tg, kg, g1, pg1,
// gf1, tg1 are accepted. SafeC local/global ptr and fn-ptr params do not
// lower and `f16` is reserved, so __fp16 becomes an i32 alias `fp16` and
// every declaration keeps its name as a plain fn/typedef-shaped stub:
// the bare forms become fns taking/returning fp16 (well formed, the
// upstream errors are not reproduced), the star forms become fns taking
// i32 (pointer param lowered to its integer lane -- a ptr param would
// not lower). Function-pointer typedefs tf/tg/tf1/tg1 and variables
// pf/pg/pf1/gf1 become the corresponding plain fns/pf_vars returning/
// taking fp16. kg/kf K&R definitions become ordinary fns. main added
// (C has none) and calls every fn, checking the i32 lanes.
type fp16 = i32;
type tf = fp16;
type tg = i32;

fn f(p0: fp16) -> void { }
fn g(p0: i32) -> void { }
fn pf(p0: fp16) -> void { }
fn pg(p0: i32) -> void { }
fn tf_stub(p0: fp16) -> void { }
fn tg_stub(p0: i32) -> void { }
fn kf(a: fp16) -> void { }
fn kg(a: i32) -> void { }

fn f1() -> fp16 { return 0; }
fn g1() -> i32 { return 0; }
fn pf1() -> fp16 { return 0; }
fn gf1() -> i32 { return 0; }
fn tf1_stub() -> fp16 { return 0; }
fn tg1_stub() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    f(0);
    g(0);
    pf(0);
    pg(0);
    tf_stub(1);
    tg_stub(2);
    kf(0);
    kg(0);
    if (f1() != 0) { bad += 1; }
    if (g1() != 0) { bad += 1; }
    if (pf1() != 0) { bad += 1; }
    if (gf1() != 0) { bad += 1; }
    if (tf1_stub() != 0) { bad += 1; }
    if (tg1_stub() != 0) { bad += 1; }
    return bad;
}
