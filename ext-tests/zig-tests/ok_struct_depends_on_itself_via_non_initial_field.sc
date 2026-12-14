// source: refs/zig/test/errors/struct_depends_on_itself_via_non_initial_field
// tags: portable zig
// skip: struct depending on itself via @sizeOf(A) array field is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
