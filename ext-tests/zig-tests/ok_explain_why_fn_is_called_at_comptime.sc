// source: refs/zig/test/errors/explain_why_fn_is_called_at_comptime
// tags: portable zig
// skip: comptime-only struct return due to fn field is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
