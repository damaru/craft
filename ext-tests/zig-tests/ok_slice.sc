// source: refs/zig/test/behavior/slice.zig
// tags: portable zig
// c-note: slice behaviour modelled with a plain array and bounds-checked indices; scalar search replicated over the array
fn main() -> i32 {
    var a: [4]i32 = [10, 20, 30, 40];
    var sum: i32 = 0;
    var i: i32 = 0;
    while (i < 4) {
        sum += a[i];
        i += 1;
    }
    if (sum != 100) { return 1; }
    if (a[0] != 10) { return 1; }
    if (a[3] != 40) { return 1; }
    return 0;
}
