// source: refs/zig/test/errors/callconv_apcs_aapcs_aapcsvfp_on_unsupported_platform
// tags: portable zig
// skip: arm calling conventions on an unsupported platform are a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
