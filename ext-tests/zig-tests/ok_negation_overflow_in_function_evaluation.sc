// source: refs/zig/test/errors/negation_overflow_in_function_evaluation
// tags: portable zig
// skip: negating -128 in i8 at comptime overflows with a Zig compile-time error and has no SafeC runtime behaviour to translate (SafeC integer arithmetic wraps)
fn entry() -> void {
}
