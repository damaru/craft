// source: refs/zig/test/errors/non-exhaustive_enum_specifies_every_value
// tags: portable zig
// skip: enum(u1) marking itself non-exhaustive while specifying every value is a Zig compile-time error with no SafeC runtime behaviour to translate
fn entry() -> void {
}
