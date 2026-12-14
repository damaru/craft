// source: refs/zig/test/errors/out_of_bounds_index
// tags: portable zig
// skip: comptime slice bounds beyond the array (end 6/5 on len 4, start > end) are Zig compile-time errors with no SafeC runtime behaviour to translate
fn entry() -> void {
}
