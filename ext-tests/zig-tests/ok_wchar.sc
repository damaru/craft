// source: refs/zig/test/c/wchar.zig
// tags: portable zig needs-libc
// c-note: wcsnlen limb kept via hand extern over c_int wide chars; wcsdup limb dropped as its allocation/ownership behaviour has no direct SafeC spelling here
extern "C" {
    fn wcsnlen(s: ptr const c_int, maxlen: usize) -> usize;
}
fn main() -> i32 {
    var w: [6]c_int = [72, 101, 108, 108, 111, 0];
    var p: ptr c_int = null;
    p = raw_ptr(w) as ptr c_int;
    if ((wcsnlen(p, 3)) != 3) { return 1; }
    if ((wcsnlen(p, 4)) != 4) { return 1; }
    if ((wcsnlen(p, 5)) != 5) { return 1; }
    if ((wcsnlen(p, 6)) != 5) { return 1; }
    return 0;
}
