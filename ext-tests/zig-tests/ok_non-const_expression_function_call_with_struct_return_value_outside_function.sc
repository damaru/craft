// source: refs/zig/test/errors/non-const_expression_function_call_with_struct_return_value_outside_function
// tags: portable zig
// skip: container-level initializer calling a function with a side effect is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
