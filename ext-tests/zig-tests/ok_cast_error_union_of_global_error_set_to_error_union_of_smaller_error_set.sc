// source: refs/zig/test/errors/cast_error_union_of_global_error_set_to_error_union_of_smaller_error_set
// tags: portable zig
// skip: casting an error union with the global error set to a smaller error set is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
