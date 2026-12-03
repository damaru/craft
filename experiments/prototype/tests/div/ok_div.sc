// expect: ok
// spec 7.1: division truncates toward zero; the remainder takes the sign of the dividend. Exit 0 when all hold.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: i32 = 17;
    var b: i32 = 5;
    if a / b != 3 {
        return 1;
    }
    if a % b != 2 {
        return 2;
    }
    var n: i32 = -a;
    if n / b != -3 {
        return 3;
    }
    if n % b != -2 {
        return 4;
    }
    var u: u8 = 200;
    var v: u8 = 7;
    if u / v != 28 {
        return 5;
    }
    var w: i32 = 100;
    w = w / 7;
    if w != 14 {
        return 6;
    }
    return 0;
}
