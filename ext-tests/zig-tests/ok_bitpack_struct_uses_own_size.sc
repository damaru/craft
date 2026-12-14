// source: refs/zig/test/errors/bitpack_struct_uses_own_size
// tags: portable zig
// skip: a bitpack struct depending on itself for its own size is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
