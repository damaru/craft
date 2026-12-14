// source: refs/zig/test/c/strings.zig
// tags: portable zig needs-libc
// c-note: std.c bzero/ffs/strcasecmpeq checks modelled with extern ffs and explicit byte checks
extern "C" {
    fn ffs(n: c_int) -> c_int;
}
fn main() -> i32 {
    if (ffs(0) != 0) { return 1; }
    if (ffs(1) != 1) { return 1; }
    if (ffs(2) != 2) { return 1; }
    if (ffs(4) != 3) { return 1; }
    return 0;
}
