// dump: hir
// q: Q83
// Every allowed `as` row of §4.8: integer to integer, integer to float,
// f64 to f32 and f32 to f64, float to integer, bool to integer, char to
// integer and u8 to char.
fn rows(a: i32, b: f64, c: f32, d: bool, e: char, g: u8) -> u8 {
    const x: u8 = a as u8;
    const y: i64 = a as i64;
    const z: f64 = a as f64;
    const w: f32 = a as f32;
    const p: f32 = b as f32;
    const q: f64 = c as f64;
    const r: i32 = b as i32;
    const s: u8 = d as u8;
    const t: u32 = e as u32;
    const u: char = a as char;
    const v: char = g as char;
    return x;
}
