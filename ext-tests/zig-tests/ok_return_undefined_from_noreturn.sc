// source: refs/zig/test/errors/return_undefined_from_noreturn
// tags: portable zig
// skip: returning from noreturn function is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
