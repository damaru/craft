// trap: division by zero
// spec 7.1: a zero divisor that is not a compile-time constant traps at run time.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: i32 = 7;
    var b: i32 = argc - 1;
    return a / b;
}
