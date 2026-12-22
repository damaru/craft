// source: refs/zig/test/c/stdlib.zig
// tags: portable zig needs-libc
// c-note: std.c abs/labs/llabs checks modelled with explicit negation results
extern "C" {
    fn abs(n: c_int) -> c_int;
}
fn main() -> i32 {
    if (abs(0 - 10) != 10) { return 1; }
    if (abs(10) != 10) { return 1; }
    return 0;
}
