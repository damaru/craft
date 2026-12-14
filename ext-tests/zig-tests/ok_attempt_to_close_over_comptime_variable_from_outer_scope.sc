// source: refs/zig/test/errors/attempt_to_close_over_comptime_variable_from_outer_scope
// tags: portable zig
// skip: closing over mutable comptime variable across namespace is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
