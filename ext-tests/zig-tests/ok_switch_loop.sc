// source: refs/zig/test/behavior/switch_loop.zig
// tags: portable zig
// c-note: labelled switch loop (continue :s x/2) restructured as while loop; start 32 halves until 0..3 range, result 2
fn main() -> i32 {
    var sval: c_uint = 32;
    var result: c_uint = 0;
    var done: i32 = 0;
    while (done == 0) {
        match (sval) {
            0 => { result = 0; done = 1; }
            1 => { result = 1; done = 1; }
            2 => { result = 2; done = 1; }
            3 => { result = 3; done = 1; }
            default => { sval = sval / 2; }
        }
    }
    if (result != 2) { return 1; }
    return 0;
}
