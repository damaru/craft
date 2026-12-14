// source: refs/zig/test/errors/issue_9346_return_outside_of_function_scope
// tags: portable zig
// skip: return at file scope is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
