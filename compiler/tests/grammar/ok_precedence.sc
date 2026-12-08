// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// grammar.md 2.8: one statement per level, loosest to tightest (parse only; the dump is the golden).
struct P { x: i32, y: i32 }

fn main() -> i32 {
    const l11 = a || b && c;
    const l9 = a && b || c && d;
    const l8 = a + 1 < b << 2;
    const l7a = a & b & c;
    const l7x = a ^ b ^ c;
    const l7o = a | b | c;
    const l7m = a | (b & c) == d & e;
    const l6 = a << b + c >> d;
    const l5 = a + b * c - d % e / f;
    const l4 = a * b as u8;
    const l3a = -x as u8;
    const l3b = *p as u64;
    const l3c = &x as u64;
    const l3d = a as u8 as u16;
    const l2 = - ! ~ *p;
    const l1 = f(a, b)[i].g.h(c)[1..n].len;
    const r1 = a[lo..hi];
    const r2 = &a[lo..hi];
    const r3 = a[..hi];
    const r4 = a[lo..];
    const r5 = a[..];
    const r6 = a[lo..=hi + 1];
    const r7 = &a[0..n].len;
    const r8 = s[x << 1..y || z];
    const o1 = a || b or c && d;
    const o2 = x or else (e) { return 1; };
    const o3 = f(a)?.g;
    const o4 = t.0.1;
    const o5 = - -x;
    const sl = P { x: 1, y: 2 };
    const inn = f(P { x: 1, y: 2 }, a[P { x: 1, y: 2 }.x]);
    if q == (P { x: 1, y: 2 }) {
        return 1;
    }
    while a < b {
        return 2;
    }
    return 0;
}
