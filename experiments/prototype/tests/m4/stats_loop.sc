// stats_loop.sc: a 1000-iteration loop at compile time; --stats reports its steps (E2f).

unsafe fn print_i32(x: i32) -> void;

comptime fn sum_to(n: i32) -> i32 {
    var total: i32 = 0;
    var i: i32 = 0;
    while i < n {
        total = total + i;
        i = i + 1;
    }
    return total;
}

const TOTAL: i32 = sum_to(1000);

fn main() -> void {
    unsafe { print_i32(TOTAL); }
}
