// source: refs/zig/test/errors/ptrFromInt_with_misaligned_address
// tags: portable zig
// skip: @ptrFromInt(5) to an align(4) pointer type is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
