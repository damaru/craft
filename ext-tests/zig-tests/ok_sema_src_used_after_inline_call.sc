// source: refs/zig/test/errors/sema_src_used_after_inline_call
// tags: portable zig
// skip: signed-to-unsigned coercion in inline call chain is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
