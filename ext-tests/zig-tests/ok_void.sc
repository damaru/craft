// source: refs/zig/test/behavior/void.zig
// tags: portable zig
// c-note: void slice iteration modelled as counter loop; zero-sized void type itself has no SafeC spelling and is dropped
fn main() -> i32 {
    var j: i32 = 0;
    var i: i32 = 0;
    while (i < 10) {
        if (i != j) { return 1; }
        j += 1;
        i += 1;
    }
    if (j != 10) { return 1; }
    return 0;
}
