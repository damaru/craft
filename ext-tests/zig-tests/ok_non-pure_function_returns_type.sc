// source: refs/zig/test/errors/non-pure_function_returns_type
// tags: portable zig
// skip: type-returning function mutating a global at comptime is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
