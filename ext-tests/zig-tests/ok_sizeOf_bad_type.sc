// source: refs/zig/test/errors/sizeOf_bad_type
// tags: portable zig
// skip: @sizeOf on null/comptime_int/noreturn/function types is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
