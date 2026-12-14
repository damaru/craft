// source: refs/zig/test/c/unistd.zig
// tags: portable zig needs-libc
// c-note: swab byte-swap behaviour kept; getresuid/getresgid limbs require musl-only std.c surface with no SafeC counterpart and are dropped
extern "C" {
    fn swab(from: ptr const c_char, to: ptr c_char, n: c_int) -> void;
}
fn main() -> i32 {
    var src: str = "abcd";
    var dst: str = "....";
    var dst2: str = "....";
    swab(raw_ptr(src) as ptr const c_char, raw_ptr(dst) as ptr c_char, 4);
    if ((dst[0] as i32) != 98) { return 1; }
    if ((dst[1] as i32) != 97) { return 1; }
    if ((dst[2] as i32) != 100) { return 1; }
    if ((dst[3] as i32) != 99) { return 1; }
    swab(raw_ptr(src) as ptr const c_char, raw_ptr(dst2) as ptr c_char, 2);
    if ((dst2[0] as i32) != 98) { return 1; }
    if ((dst2[1] as i32) != 97) { return 1; }
    return 0;
}
