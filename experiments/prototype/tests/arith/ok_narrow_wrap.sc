// expect: ok
// spec 4.1, B2d: u16 and u8 operations wrap at their own width, not at int width.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: u16 = 65535;
    var b: u16 = a * a;
    if b != 1 {
        return 1;
    }
    var c: u16 = a + 2;
    if c != 1 {
        return 2;
    }
    var d: u8 = 200;
    if d + d >= d {
        return 3;
    }
    var s: i8 = 127;
    var t: i8 = s + 1;
    if t >= 0 {
        return 4;
    }
    var p: i8 = -t;
    if p != t {
        return 5;
    }
    return 0;
}
