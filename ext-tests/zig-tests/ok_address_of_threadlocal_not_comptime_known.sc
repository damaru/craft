// source: refs/zig/test/errors/address_of_threadlocal_not_comptime_known
// tags: portable zig
// skip: threadlocal initializer must be comptime-known is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
