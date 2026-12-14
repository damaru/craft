// source: refs/zig/test/errors/callconv_preserve_none_on_unsupported_platform
// tags: portable zig
// skip: preserve-none calling conventions on an unsupported platform are a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
