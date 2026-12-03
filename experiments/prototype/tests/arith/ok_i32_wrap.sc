// expect: ok
// spec 4.1, Q19: integer arithmetic wraps; signed overflow is not undefined. Exit 0 when every check holds.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var x: i32 = 2147483647;
    var y: i32 = x + 1;
    if y >= 0 {
        return 1;
    }
    var m: i32 = y - 1;
    if m != 2147483647 {
        return 2;
    }
    var n: i32 = -y;
    if n >= 0 {
        return 3;
    }
    var k: i32 = x;
    k += 1;
    if k >= 0 {
        return 4;
    }
    var a: i64 = 4611686018427387904;
    var b: i64 = a * 4;
    if b != 0 {
        return 5;
    }
    return 0;
}
