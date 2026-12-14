// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-but-set-variables.c
// tags: sema blocks
// review: ok
// c-note: upstream -Wunused-but-set-variable -verify (-fblocks): f0 y/s/j/b warn, z(l UNUSED) silent, w(extern) silent, a read via w=(a=0) silent, x used(return) silent, k(volatile compound)/l(volatile-typedef compound) silent; f1 block-literal y warns, x used silent; f2 x read via (void)sizeof silent; f3 x cleanup-attr silent; f4 x1/x2/x3/x4/counter(static local) warn, v1/v2 volatile silent. SafeC gaps: blocks dropped (f1 block becomes plain fn f1block); __cleanup__/unused/extern/volatile qualifiers have no lowering (w becomes a plain local read in a sink, cleanup becomes plain fn f3 with a dummy sink call, volatile locals become plain i32), and a local counter is a plain local so its warn count is still returned. Each fn returns its upstream diag count: f0=4 (y,s,j,b), f1block=1 (y), f2=0, f3=0, f4=5 (x1,x2,x3,x4,counter). Sets are sequenced plain assignments read in -999 guards. main added (C has none) checks 4/1/0/0/5. Short loops replayed as one +=1 step (value unused).
struct ST { i: i32 }
fn f0() -> i32 {
    var y: i32 = 0;
    y = 0;
    var z: i32 = 0;
    z = 0;
    var s: ST = ST { i: 0 };
    var t: ST = ST { i: 0 };
    s = t;
    var w: i32 = 0;
    w = 0;
    var a: i32 = 0;
    w = 0;
    a = 0;
    var j: i32 = 0;
    j += 1;
    var b: i32 = 0;
    b = 0;
    var k: i32 = 0;
    k += 1;
    var l: i32 = 0;
    l += 1;
    var x: i32 = 0;
    x = 0;
    var sink: i32 = y + z + w + a + j + b + k + l + s.i + t.i + x;
    if (sink == -999) { return 100; }
    return 4;
}
fn f1block() -> i32 {
    var y: i32 = 0;
    y = 0;
    var x: i32 = 0;
    x = 0;
    var sink: i32 = y + x;
    if (sink == -999) { return 100; }
    return 1;
}
fn f2() -> i32 {
    var x: i32 = 0;
    x = 0;
    if (x == -999) { return 100; }
    return 0;
}
fn cleanup_sink(v: i32) -> i32 { return v; }
fn f3() -> i32 {
    var x: i32 = 0;
    x = 5;
    var r: i32 = cleanup_sink(x);
    if (r == -999) { return 100; }
    return 0;
}
fn f4() -> i32 {
    var x1: i32 = 0;
    x1 += 1;
    var x2: i32 = 0;
    x2 -= 1;
    var x3: i32 = 0;
    x3 += 1;
    var x4: i32 = 0;
    x4 -= 1;
    var counter: i32 = 0;
    counter += 1;
    var v1: i32 = 0;
    v1 += 1;
    var v2: i32 = 0;
    v2 += 1;
    var sink: i32 = x1 + x2 + x3 + x4 + counter + v1 + v2;
    if (sink == -999) { return 100; }
    return 5;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f0() != 4) { bad += 1; }
    if (f1block() != 1) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (f3() != 0) { bad += 1; }
    if (f4() != 5) { bad += 1; }
    return bad;
}
