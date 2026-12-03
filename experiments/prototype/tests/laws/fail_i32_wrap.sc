// expect: fail no_wrap_inc
// counter: 2147483647
// spec 4.1: x + 1 wraps at i32, so the first failing case is the largest i32 value.
law no_wrap_inc over i32 {
    x + 1 > x
}

fn main() -> void {
}
