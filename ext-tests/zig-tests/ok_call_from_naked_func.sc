// source: refs/zig/test/errors/call_from_naked_func
// tags: portable zig
// skip: runtime calls from a naked function are a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
