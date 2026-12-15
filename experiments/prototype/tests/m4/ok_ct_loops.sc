// ok_ct_loops.sc (G6): the interpreter runs break, continue, every compound assignment operator and a
// function body's tail expression in a compile-time function; `when` picks the branch by its value.
unsafe fn print_i32(x: i32) -> void;

comptime fn calc(n: i32) -> i32 {
    var s: i32 = 0;
    var i: i32 = 0;
    while i < 100 {
        i += 1;
        if i > n {
            break;
        }
        if i % 2 == 0 {
            continue;
        }
        s += i;
    }
    s <<= 1;
    s |= 1;
    s ^= 2;
    s *= 3;
    s
}

fn main() -> void {
    when (calc(6) == 51) {
        unsafe { print_i32(1); }
    } else {
        unsafe { print_i32(0); }
    }
}
