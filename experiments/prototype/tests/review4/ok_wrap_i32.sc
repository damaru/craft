// expect: ok
// R4-12 (spec Q19, 4.1): i32 overflow wraps to the negative minimum, at compile time and at run time
comptime fn over() -> i32 {
    var m: i32 = 2147483647;
    return m + 1;
}
const K: i32 = 2147483647 + 1;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var m: i32 = 2147483647;
    var n: i32 = m + 1;
    if n != -2147483648 {
        return 1;
    }
    if K != -2147483648 {
        return 2;
    }
    const v: i32 = over();
    if v != -2147483648 {
        return 3;
    }
    return argc - 1;
}
