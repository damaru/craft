// source: refs/zig/test/errors/branch_in_comptime_only_scope_uses_condbr_inline
// tags: portable zig
// skip: a runtime value used in a comptime-only @shuffle mask is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
