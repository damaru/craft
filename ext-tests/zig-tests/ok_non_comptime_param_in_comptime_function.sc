// source: refs/zig/test/errors/non_comptime_param_in_comptime_function
// tags: portable zig
// skip: runtime value passed to a comptime-only type-returning function is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
