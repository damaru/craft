// source: refs/zig/test/behavior/prefetch.zig
// tags: portable zig
// c-note: @prefetch is a hardware hint with no observable behaviour and no SafeC spelling; dropped with this note, the array/length it touches are kept and read so the fixture's values are still exercised
fn main() -> i32 {
    var a: [2]c_uint = [42, 42];
    var a_len: usize = 2;
    var sum: c_uint = a[0] + a[1];
    if (a_len != 2) {
        return 1;
    }
    if (sum != 84) {
        return 1;
    }
    return 0;
}
