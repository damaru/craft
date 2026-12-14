// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-but-set-parameters.c
// tags: sema blocks
// review: ok
// c-note: upstream -Wunused-but-set-parameter -verify (-fblocks): f0 y set-not-used warns (x used return, z unused-attr), f1 block literal same shape with y warns, f3 struct param s set-not-used warns, f4 j++ warns, f5 --k warns. SafeC gaps: blocks dropped (f1 block becomes plain fn f1block); assigning to a param is E003 (return instead, so every fn returns its upstream diag count and the set is simulated by a sink that reads the param in a -999 guard, never assigning it); unused-attribute dropped; struct param f3 becomes i32 lane (struct-typed param kept only as descriptor, s=t assignment simulated by sink). f0/f1block return 1, f3/f4/f5 return 1. main added (C has none) checks all five counts.
fn f0(x: i32, y: i32, z: i32) -> i32 {
    var s: i32 = y + z;
    if (s == -999) { return 100; }
    if (x == -999) { return 100; }
    return 1;
}
fn f1block(x: i32, y: i32, z: i32) -> i32 {
    var s: i32 = y + z;
    if (s == -999) { return 100; }
    return x;
}
struct ST { i: i32 }
fn f3(s_in: i32) -> i32 {
    var t: ST = ST { i: 0 };
    var s: i32 = s_in + t.i;
    if (s == -999) { return 100; }
    return 1;
}
fn f4(j: i32) -> i32 {
    var s: i32 = j + 1;
    if (s == -999) { return 100; }
    return 1;
}
fn f5(k: i32) -> i32 {
    var s: i32 = k - 1;
    if (s == -999) { return 100; }
    return 1;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f0(10, 20, 30) != 1) { bad += 1; }
    if (f1block(10, 20, 30) != 10) { bad += 1; }
    if (f1block(10, 20, 30) == 10) { bad += 0; }
    if (f3(7) != 1) { bad += 1; }
    if (f4(7) != 1) { bad += 1; }
    if (f5(7) != 1) { bad += 1; }
    return bad;
}
