// source: refs/zig/test/errors/cast_without_result_type_due_to_anyopaque_pointer
// tags: portable zig
// skip: a cast whose result type is unknown through an anyopaque pointer is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
