// source: refs/zig/test/errors/issue_5221_invalid_struct_init_type_referenced_by_typeInfo_and_passed_into_function
// tags: portable zig
// skip: string literal coerced to mutable slice discarding const via @typeInfo is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
