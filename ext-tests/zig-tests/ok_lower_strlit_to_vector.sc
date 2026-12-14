// source: refs/zig/test/behavior/lower_strlit_to_vector.zig
// tags: portable zig
// c-note: string literal lowered to @Vector(32,u8) then back to array modelled as plain 32-byte array copy; vectors have no SafeC spelling, expect failures become return 1
fn main() -> i32 {
    const s: str = "0123456789abcdef0123456789ABCDEF";
    var arr: [32]u8 = [0, ..];
    var i: usize = 0;
    while (i < 32) {
        arr[i] = s[i];
        i += 1;
    }
    i = 0;
    while (i < 32) {
        if (s[i] != arr[i]) {
            return 1;
        }
        i += 1;
    }
    return 0;
}
