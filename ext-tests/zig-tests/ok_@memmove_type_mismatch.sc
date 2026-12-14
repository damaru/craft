// source: refs/zig/test/errors/@memmove_type_mismatch
// tags: portable zig
// skip: @memmove with mismatched pointer element types (u8 vs u16, all slice/pointer forms) is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
