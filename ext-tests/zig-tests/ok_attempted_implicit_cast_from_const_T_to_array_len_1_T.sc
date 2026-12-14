// source: refs/zig/test/errors/attempted_implicit_cast_from_const_T_to_array_len_1_T
// tags: portable zig
// skip: *const i32 cast discarding const to *[1]i32 is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
