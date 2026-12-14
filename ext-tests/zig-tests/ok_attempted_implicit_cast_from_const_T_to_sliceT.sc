// source: refs/zig/test/errors/attempted_implicit_cast_from_const_T_to_sliceT
// tags: portable zig
// skip: *const u32 cast discarding const to []u32 is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
