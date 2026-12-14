// source: refs/zig/test/errors/non-const_switch_number_literal
// tags: portable zig needs-libc
// c-note: switch result used as comptime_int is a Zig compile-time error; modelled as a real runtime match on bar() returning 2, expecting the 1,2 arm value 1
fn bar() -> i32 {
    return 2;
}

fn main() -> i32 {
    var x: i32 = 3;
    match (bar()) {
        1 | 2 => { x = 1; }
        3 | 4 => { x = 2; }
        default => { x = 3; }
    }
    if (x != 1) {
        return 1;
    }
    return 0;
}
