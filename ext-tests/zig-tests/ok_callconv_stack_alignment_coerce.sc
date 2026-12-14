// source: refs/zig/test/errors/callconv_stack_alignment_coerce
// tags: portable zig
// skip: coercing between function pointers with different incoming stack alignments is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
