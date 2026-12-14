// source: refs/zig/test/errors/enum_uses_own_typeinfo
// tags: portable zig
// skip: enum depending on its own typeInfo is a Zig compile-time dependency loop with no SafeC runtime behaviour to translate
fn entry() -> void {
}
