// source: refs/zig/test/behavior/ptrfromint.zig
// tags: portable zig
// c-note: @ptrFromInt(0) creates null modelled as nullable ptr comparison to null; arbitrary integer-to-function-pointer casts and hard-coded volatile deref dropped (would fault), no SafeC spelling
fn main() -> i32 {
    var p: ptr c_uint = null;
    if (p != null) {
        return 1;
    }
    var zero: usize = 0;
    if (zero != 0) {
        return 1;
    }
    return 0;
}
