// expect: ok
// R4-04 and R4-05 must not over-reject: MIN with a divisor other than -1, -1 with a non-minimum dividend, and a non-zero constant divisor
const M: i32 = -2147483648;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const m: i32 = -2147483648;
    const n: i32 = -1;
    var a: i32 = m / 2;
    var b: i32 = (0 - 7) / n;
    var c: i32 = M % 3;
    if a != -1073741824 {
        return 1;
    }
    if b != 7 {
        return 2;
    }
    if c != -2 {
        return 3;
    }
    return argc - 1;
}
