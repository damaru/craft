// source: refs/zig/test/errors/callconv_signal_on_unsupported_platform
// tags: portable zig
// skip: the avr_signal calling convention on an unsupported platform is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
