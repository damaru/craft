// source: refs/zig/test/behavior/switch.zig
// tags: portable zig
// c-note: switch with numbers/ranges modelled with match; 13 prong and range prongs kept
fn main() -> i32 {
    var x: i32 = 13;
    var result: i32 = 0;
    match (x) {
        1 | 2 | 3 => { result = 0; }
        13 => { result = 1; }
        default => { result = 0; }
    }
    if (result != 1) { return 1; }
    return 0;
}
