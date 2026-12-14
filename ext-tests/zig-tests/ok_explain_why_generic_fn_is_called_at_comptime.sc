// source: refs/zig/test/errors/explain_why_generic_fn_is_called_at_comptime
// tags: portable zig
// skip: generic fn with comptime-only return type called at comptime is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
