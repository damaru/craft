// expect: E300 line 9
// Calling a function with a `using` capability outside any `provide` or `using` scope.

fn add_bias(x: i32) -> i32 using (bias: i32) {
    return x + bias;
}

fn main() -> i32 {
    return add_bias(5);
}
