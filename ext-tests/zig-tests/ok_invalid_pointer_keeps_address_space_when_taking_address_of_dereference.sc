// source: refs/zig/test/errors/invalid_pointer_keeps_address_space_when_taking_address_of_dereference
// tags: portable zig
// skip: &a.* keeps .gs address space vs generic return is a Zig error; SafeC has no address spaces
fn entry() -> void {
}
