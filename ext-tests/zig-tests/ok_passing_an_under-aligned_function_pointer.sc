// source: refs/zig/test/errors/passing_an_under-aligned_function_pointer
// tags: portable zig
// skip: align(4) fn pointer passed where align(8) is expected is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
