// source: refs/zig/test/errors/compile_log_statement_inside_function_which_must_be_comptime_evaluated
// tags: portable zig
// skip: @compileLog inside a comptime-evaluated generic function is a Zig compile-time diagnostic with no SafeC runtime behaviour to translate
fn entry() -> void {
}
