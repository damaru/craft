// source: refs/zig/test/behavior/splat.zig
// tags: portable zig
// c-note: @splat array fill modelled with explicit fill loop over plain array
fn main() -> i32 {
    var arr: [10]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var i: i32 = 0;
    while (i < 10) {
        arr[i] = 123;
        i += 1;
    }
    if (arr[0] != 123) { return 1; }
    if (arr[9] != 123) { return 1; }
    return 0;
}
