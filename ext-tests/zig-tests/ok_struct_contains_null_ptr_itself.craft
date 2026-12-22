// source: refs/zig/test/behavior/struct_contains_null_ptr_itself.zig
// tags: portable zig
// c-note: optional pointer to containing struct modelled as nullable ptr flag; null check kept
fn main() -> i32 {
    var p: ptr i32 = null;
    if (p != null) { return 1; }
    return 0;
}
