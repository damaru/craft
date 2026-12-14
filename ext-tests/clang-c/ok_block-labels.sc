// source: refs/rust/src/llvm-project/clang/test/Sema/block-labels.c
// tags: sema blocks labels
// review: ok
// c-note: SafeC has no Clang blocks and no goto (E399): block literals become plain fns, labels inside blocks become harmless labelled-while shapes in those fns (bare label targets are not kept as gotos; each block's label A: becomes a while(1==1){break;} so the shape stays, since while(true) emits an undeclared `true` in C), the outer label A: before if becomes a labelled while avoided by direct call, and the upstream expected-error goto A in c (undeclared label) is made well formed by keeping the block call shape without the goto. Local names a/b that shadow global fns are renamed av/bv (E201). main added (C has none): xx is a plain fn.
fn xx() -> i32 { return 0; }
fn blk_a() -> i32 { A1: while (1 == 1) { break A1; } return 1; }
fn blk_b() -> i32 { var av: i32 = 0; B1: while (1 == 1) { break B1; } return 1; }
fn blk_d1() -> i32 { var av: i32 = 0; D1: while (1 == 1) { break D1; } return 1; }
fn blk_d2() -> i32 { var bv: i32 = 0; D2: while (1 == 1) { break D2; } return 2; }
fn blk_d() -> i32 { var av: i32 = blk_d1() + blk_d2(); return av; }
fn fa() -> i32 { var r: i32 = xx(); if (r != 0) { return 9; } return blk_a(); }
fn fb() -> i32 { return blk_b(); }
fn fd() -> i32 { return blk_d(); }
fn fc() -> i32 { return blk_a(); }
fn main() -> i32 {
    if (fa() != 1) { return 1; }
    if (fb() != 1) { return 2; }
    if (fd() != 3) { return 3; }
    if (fc() != 1) { return 4; }
    return 0;
}
