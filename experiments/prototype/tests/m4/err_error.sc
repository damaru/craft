// err_error.sc: error() in a compile-time function reached from main (E2c).

comptime fn check_size(n: i32) -> i32 {
    if n > 4 {
        error("size too large");
    }
    return n;
}

comptime fn checked(n: i32) -> i32 {
    return check_size(n + 10);
}

fn main() -> void {
    const size: i32 = checked(1);
}
