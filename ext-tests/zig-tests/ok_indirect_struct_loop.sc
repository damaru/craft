// source: refs/zig/test/errors/indirect_struct_loop
// tags: portable zig
// skip: A->B->C->A struct dependency loop is a Zig type error with no SafeC runtime behaviour
fn entry() -> void {
}
