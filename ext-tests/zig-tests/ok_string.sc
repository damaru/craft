// source: refs/zig/test/c/string.zig
// tags: portable zig needs-libc
// c-note: std.c strncmp checks modelled with extern strncmp over named string literals
extern "C" {
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
fn main() -> i32 {
    const sa: str = "a";
    const sb: str = "b";
    if (strncmp(raw_ptr(sa) as ptr const c_char, raw_ptr(sb) as ptr const c_char, 1) >= 0) { return 1; }
    if (strncmp(raw_ptr(sb) as ptr const c_char, raw_ptr(sa) as ptr const c_char, 1) <= 0) { return 1; }
    return 0;
}
