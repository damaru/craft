// expect: fail non_negative
// Violated by exactly one input, x = 0.
fn shift(x: i32) -> i32 {
    if x == 0 {
        return -1;
    }
    return x * x;
}

law non_negative over i32 {
    shift(x) >= 0
}

fn main() -> void {
}
