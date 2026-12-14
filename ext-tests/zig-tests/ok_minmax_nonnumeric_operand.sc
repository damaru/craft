// source: refs/zig/test/errors/minmax_nonnumeric_operand
// tags: portable zig
// skip: @min/@max on non-numeric operands (type/void/bool/pointer/array/struct/null/nullable/error-union/enum/union/fn) is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
