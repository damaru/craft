// source: refs/zig/test/behavior/tuple_declarations.zig
// tags: portable zig
// c-note: tuple type-info tests are comptime-only and dropped; runtime tuple value modelled as struct with two fields (1, "foo") and concatenation as second pair (2, "bar")
struct T {
    f0: c_uint,
    f1: str,
}
fn main() -> i32 {
    var t: T = T { f0: 1, f1: "foo" };
    if (t.f0 != 1) { return 1; }
    if (t.f1[0] as i32 != 102) { return 1; }
    var t2: T = T { f0: 2, f1: "bar" };
    if (t2.f0 != 2) { return 1; }
    if (t2.f1[0] as i32 != 98) { return 1; }
    return 0;
}
