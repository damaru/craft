// source: refs/zig/test/errors/struct_uses_sizeof_self_as_array_len
// tags: portable zig
// skip: struct using @sizeOf(self) as array length is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
