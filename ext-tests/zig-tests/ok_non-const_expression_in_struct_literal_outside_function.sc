// source: refs/zig/test/errors/non-const_expression_in_struct_literal_outside_function
// tags: portable zig
// skip: container-level struct initializer calling an extern fn is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
