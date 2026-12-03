// expect: ok
// R4-14 (spec 7.1): *=, /= and %= on integers; a u8 product wraps (Q19)
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var x: i32 = 7;
    x *= 3;
    if x != 21 {
        return 1;
    }
    x /= 4;
    if x != 5 {
        return 2;
    }
    x %= 3;
    if x != 2 {
        return 3;
    }
    var u: u8 = 200;
    u *= 2;
    if u != 144 {
        return 4;
    }
    var f: f64 = 3.0;
    f *= 2.0;
    if f != 6.0 {
        return 5;
    }
    return argc - 1;
}
