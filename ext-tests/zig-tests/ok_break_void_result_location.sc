// source: refs/zig/test/errors/break_void_result_location
// tags: portable zig
// skip: using the void result of for/while/block expressions as a usize is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
