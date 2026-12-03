// expect: fail non_negative
// square wraps at i32 (spec 4.1): square(-443304856) is negative, so this law does not hold.
fn square(x: i32) -> i32 {
    return x * x;
}

law non_negative over i32 {
    square(x) >= 0
}

fn main() -> void {
}
