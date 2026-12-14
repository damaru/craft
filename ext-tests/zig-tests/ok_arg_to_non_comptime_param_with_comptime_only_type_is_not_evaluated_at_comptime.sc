// source: refs/zig/test/errors/arg_to_non_comptime_param_with_comptime_only_type_is_not_evaluated_at_comptime
// tags: portable zig
// skip: comptime-only type depending on runtime control flow is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
