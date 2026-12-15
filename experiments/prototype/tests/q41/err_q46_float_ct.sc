// expect: floating-point values are not supported in compile-time code
// Q46 (R6-11): a float value in compile-time code is a compile error, even if the function is not called
comptime fn f() -> i32 {
    var x: f64 = 0.0 - 2.9;
    return x as i32;
}

fn main() -> void {
}
