// expect: ok
// R4-07a: a slot reused after an inner const goes out of scope must not keep its initializer (valid program)
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var s: i32 = 0;
    if argc > 100 {
        const z: i32 = 0;
        s = z;
    }
    var i: i32 = 1;
    while i < 3 {
        s = s + 10 / i;
        i = i + 1;
    }
    return s - 15;
}
