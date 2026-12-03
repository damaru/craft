// ok: integer and float arithmetic, literal typing, casts, comparisons
const LIMIT: u8 = 200;
const BIG: u64 = 5000000000;
const NEG: i64 = -5;

fn arith(a: u8, b: u8) -> u8 {
    const sum: u8 = a + b;
    const diff: u8 = a - b;
    const prod: u8 = a * 2;
    return sum + diff + prod;
}

fn widen(x: u8) -> u64 {
    const w: u64 = x as u64;
    return w * 3 + 1;
}

fn compare(a: i64, b: i64) -> bool {
    return a < b && b >= -10 || a == 0;
}

fn floats(x: f64) -> f64 {
    const half: f64 = x / 2.0;
    const f: f32 = 1.5;
    return half + (f as f64);
}

fn inferred() -> i32 {
    const k = 7;
    var v = 3;
    v = v * k + 1;
    return v % 4;
}

fn main() -> void {
    const r: u8 = arith(3, 4);
    const w: u64 = widen(r);
    const c: bool = compare(1, 2);
    const f: f64 = floats(1.0);
    const i: i32 = inferred();
    const big: u64 = BIG + (w as u64);
    const n: i64 = NEG * 2;
    const lim: bool = r == LIMIT;
}
