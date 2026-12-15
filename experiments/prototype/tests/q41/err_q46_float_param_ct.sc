// expect: floating-point values are not supported in compile-time code
// Q46: a float type in the signature of a compile-time function is a float value in compile-time code
comptime fn g(x: f32) -> i32 {
    return 0;
}

fn main() -> void {
}
