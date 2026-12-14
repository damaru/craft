// source: refs/zig/test/errors/passing_a_not-aligned-enough_pointer_to_cmpxchg
// tags: portable zig
// skip: align(1) pointer passed to @cmpxchgWeak expecting align(4) is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
