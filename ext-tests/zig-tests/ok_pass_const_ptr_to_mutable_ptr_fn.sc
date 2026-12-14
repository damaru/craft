// source: refs/zig/test/errors/pass_const_ptr_to_mutable_ptr_fn
// tags: portable zig
// skip: passing *const []const u8 to a *[]const u8 parameter discards const, a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
