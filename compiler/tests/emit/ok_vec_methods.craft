// q: Q202
// M6c2: SIMD vec/mask methods (splat, select, reduce_add, min, max, abs, all, any).
// run: ok=1
use io = cinclude("stdio.h");

fn main() -> i32 {
    var z: vec(i32, 4);
    const a: vec(i32, 4) = z.splat(3);
    const b: vec(i32, 4) = z.splat(5);
    const sum: i32 = a.reduce_add();
    if sum != 12 { return 1; }
    const mn: vec(i32, 4) = a.min(b);
    const mx: vec(i32, 4) = a.max(b);
    if mn.reduce_add() != 12 { return 2; }
    if mx.reduce_add() != 20 { return 3; }
    const m: mask(4) = a < b;
    if !m.all() { return 4; }
    if !m.any() { return 5; }
    const sel: vec(i32, 4) = a.select(m, b);
    if sel.reduce_add() != 12 { return 6; }
    const neg: vec(i32, 4) = z.splat(-4);
    const pos: vec(i32, 4) = neg.abs();
    if pos.reduce_add() != 16 { return 7; }
    unsafe { io.printf("ok=1\n"); }
    return 0;
}
