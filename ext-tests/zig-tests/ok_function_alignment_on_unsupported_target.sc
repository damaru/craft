// source: refs/zig/test/errors/function_alignment_on_unsupported_target
// tags: portable zig
// skip: function alignment on unsupported targets (nvptx/spirv/wasm) is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
