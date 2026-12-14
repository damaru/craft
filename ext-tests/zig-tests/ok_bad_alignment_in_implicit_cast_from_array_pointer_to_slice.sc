// source: refs/zig/test/errors/bad_alignment_in_implicit_cast_from_array_pointer_to_slice
// tags: portable zig
// skip: *[10]u8 cast to []align(16)u8 is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
