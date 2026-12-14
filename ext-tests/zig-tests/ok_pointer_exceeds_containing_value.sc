// source: refs/zig/test/errors/pointer_exceeds_containing_value
// tags: portable zig
// skip: pointer arithmetic stepping before/outside the containing value (@ptrCast ptr - 1, @fieldParentPtr) is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
