// err_fuel.sc: an infinite loop in a compile-time function exhausts the fuel (E2e).

comptime fn spin() -> i32 {
    var i: i32 = 0;
    while true {
        i = i + 1;
    }
    return i;
}

fn main() -> void {
    const v: i32 = spin();
}
