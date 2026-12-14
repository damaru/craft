// source: refs/zig/test/errors/callconv_stdcall_fastcall_thiscall_on_unsupported_platform
// tags: portable zig
// skip: x86 stdcall/fastcall/thiscall conventions on an unsupported platform are a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
