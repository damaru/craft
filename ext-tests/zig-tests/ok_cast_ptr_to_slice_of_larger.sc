// source: refs/zig/test/errors/cast_ptr_to_slice_of_larger
// tags: portable zig
// skip: casting a *u8 pointer to a slice of larger elements that do not divide exactly is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
