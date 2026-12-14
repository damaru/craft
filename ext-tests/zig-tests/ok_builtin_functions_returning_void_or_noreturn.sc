// source: refs/zig/test/behavior/builtin_functions_returning_void_or_noreturn.zig
// tags: portable zig
// skip: only the return types (void/noreturn) of Zig builtins such as @atomicStore, @breakpoint and @memcpy are exercised, with no SafeC runtime behaviour to translate
fn entry() -> void {
}
