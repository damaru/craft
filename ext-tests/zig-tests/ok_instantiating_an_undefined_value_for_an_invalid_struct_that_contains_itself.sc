// source: refs/zig/test/errors/instantiating_an_undefined_value_for_an_invalid_struct_that_contains_itself
// tags: portable zig
// skip: self-containing struct Foo{x:Foo} is a Zig type error with no SafeC runtime behaviour
fn entry() -> void {
}
