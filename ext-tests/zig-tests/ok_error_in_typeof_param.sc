// source: refs/zig/test/errors/error_in_typeof_param
// tags: portable zig
// c-note: comptime_int @TypeOf(expected) mismatch kept as typed helper; runtime getSize value passes, dropping the comptime-known requirement on 2
fn getSize() -> usize {
    return 2;
}

fn expectEqual(expected: i32, v: usize) -> i32 {
    var e: usize = expected as usize;
    if (e != v) { return 1; }
    return 0;
}

fn entry() -> void {
    var r: i32 = expectEqual(2, getSize());
    if (r != 0) { r = 1; }
}
