// source: refs/zig/test/errors/missing_struct_field_in_fn_called_at_comptime
// tags: portable zig
// skip: struct initializer in comptime-called fn missing required field b is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
