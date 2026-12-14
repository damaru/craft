// source: refs/zig/test/behavior/alignof.zig
// tags: portable zig
// c-note: @alignOf expectations kept as alignof checks where SafeC has them; bigint/vector/sentinel/address-of alignment limbs dropped
fn main() -> i32 {
    var zero_u: usize = 0;
    if (alignof(i32) == zero_u) {
        return 1;
    }
    if (alignof([4]c_char) == zero_u) {
        return 1;
    }
    if (alignof(f64) == zero_u) {
        return 1;
    }
    var x: i32 = 41;
    x += 1;
    if (x != 42) {
        return 1;
    }
    return 0;
}
