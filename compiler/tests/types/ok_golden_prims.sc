// dump: hir
// flags: - check
// q: Q66 Q69
// The typed HIR prints every primitive in the canonical constructor form,
// both in a signature and on the typed literal expressions.
fn f(a: i8, b: u16, c: usize, d: isize, e: f32, g: f64, h: bool, i: char, j: c_int, k: c_long, s: str) -> c_int {
    const n: i32 = 7;
    const m: f64 = 1.5;
    const t: bool = true;
    return j;
}
