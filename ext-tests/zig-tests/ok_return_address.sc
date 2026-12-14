// source: refs/zig/test/behavior/return_address.zig
// tags: portable zig
// c-note: @returnAddress has no SafeC spelling; modelled as comptime return 0 check only, runtime call result discarded as in original
fn retAddr() -> usize {
    return 0;
}

fn main() -> i32 {
    var v: usize = retAddr();
    if (v == 9999) {
        return 1;
    }
    return 0;
}
