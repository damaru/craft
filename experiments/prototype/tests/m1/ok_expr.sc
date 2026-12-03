// expressions: precedence, unary, casts, fields, index, ranges, calls
fn helper(x: i64, y: i64) -> i64 { return x; }

fn exprs(p: ptr Holder, xs: []u8, n: u64) -> i64 {
    const a: i64 = 1 + 2 * 3 - 4 / 2 % 3;
    const b: bool = a < 3 && a >= 1 || !(a == 2) && a != 4 || a <= 0 || a > 9;
    const c: i64 = -a + (a as i64);
    const d: u8 = *p as u8;
    const e: ptr u8 = &xs[1];
    const f: u64 = (p.count) as u64;
    const g: bool = true;
    const h: ptr u8 = null;
    const k: bool = false;
    const msg: ptr u8 = "hi there";
    const s: []u8 = xs[..n];
    const t: []u8 = xs[1..n];
    const u: []u8 = xs[2..=n];
    const q: i64 = ^a;
    const z: i64 = helper(a, b as i64)[2].x;
    return a + helper(a, 1);
}
