// source: refs/zig/test/behavior/struct_contains_slice_of_itself.zig
// tags: portable zig
// c-note: struct containing slice of itself modelled with plain arrays and index checks on payloads
fn main() -> i32 {
    var children: [3]i32 = [1, 2, 3];
    var root_payload: i32 = 1234;
    if (root_payload != 1234) { return 1; }
    if (children[0] != 1) { return 1; }
    if (children[1] != 2) { return 1; }
    if (children[2] != 3) { return 1; }
    return 0;
}
