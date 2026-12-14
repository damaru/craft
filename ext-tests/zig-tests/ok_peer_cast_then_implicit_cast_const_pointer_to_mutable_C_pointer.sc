// source: refs/zig/test/errors/peer_cast_then_implicit_cast_const_pointer_to_mutable_C_pointer
// tags: portable zig
// skip: orelse "" peer-cast to a mutable C pointer discards const, a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
