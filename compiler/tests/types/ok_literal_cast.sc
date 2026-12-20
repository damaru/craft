// mode: run
// q: Q83
// ISS-170: an integer or float literal cast operand is typed by its default
// (§5: without a type from context an integer literal is i32, a float literal
// f64) before `as` is classified.  The cast target is not the operand's type:
// 1.5 as i32 is f64 -> i32, 1 as char is i32 -> char, (-1) as u8 is i32 -> u8.
fn main() -> i32 {
    var a: i32 = 1 as i32;
    var b: u64 = 0 as u64;
    var c: c_char = 'a' as c_char;
    var d: f32 = 1.5 as f32;
    var e: i32 = 1.5 as i32;
    var f: u8 = (-1) as u8;
    var g: u8 = 300 as u8;
    var h: char = 1 as char;
    var k: i32 = (1 + 2) as i32;
    if (a != 1) { return 1; }
    if (b != 0) { return 2; }
    if (c != ('a' as c_char)) { return 3; }
    if (d != 1.5) { return 4; }
    if (e != 1) { return 5; }
    if (f != 255) { return 6; }
    if (g != 44) { return 7; }
    if (h != '\u{1}') { return 8; }
    if (k != 3) { return 9; }
    return 0;
}
