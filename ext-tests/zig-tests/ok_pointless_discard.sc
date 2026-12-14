// source: refs/zig/test/errors/pointless_discard
// tags: portable zig
// skip: "_ = x" discard of a used local is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
