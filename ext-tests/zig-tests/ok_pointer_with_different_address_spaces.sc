// source: refs/zig/test/errors/pointer_with_different_address_spaces
// tags: portable zig
// skip: returning a .gs address-space pointer as .fs is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
