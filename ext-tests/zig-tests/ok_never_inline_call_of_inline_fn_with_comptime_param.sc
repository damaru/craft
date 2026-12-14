// source: refs/zig/test/errors/never_inline_call_of_inline_fn_with_comptime_param
// tags: portable zig
// skip: @call(.never_inline, ...) on an inline fn is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
