// expect: ok
// R4-12 (spec Q19, 4.1): integer arithmetic wraps at the declared width, at run time and at compile time
comptime fn wrapped() -> u8 {
    var m: u8 = 200;
    var n: u8 = m + m;
    return n;
}
const K: u8 = 200 + 200;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var m: u8 = 200;
    var n: u8 = m + m;
    if n != 144 {
        return 1;
    }
    if K != 144 {
        return 2;
    }
    const v: u8 = wrapped();
    if v != 144 {
        return 3;
    }
    return argc - 1;
}
