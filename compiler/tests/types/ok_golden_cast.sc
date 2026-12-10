// dump: hir
// flags: - check
// q: Q83
// The typed HIR after `as` conversions: the source and target types of each
// cast, and the type inference gives an unannotated integer literal.
fn f(a: i32, b: f64, c: char, d: bool, g: u8) -> u8 {
    const x: u8 = a as u8;
    const y: f32 = b as f32;
    const z: u32 = c as u32;
    const w: u8 = d as u8;
    const h: char = g as char;
    const lit: i32 = 7;
    return x;
}
