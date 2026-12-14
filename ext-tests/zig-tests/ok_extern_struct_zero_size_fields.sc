// source: refs/zig/test/behavior/extern_struct_zero_size_fields.zig
// tags: portable zig
// c-note: extern struct of zero-size fields kept as empty struct value; zero-size field layout has no SafeC runtime check beyond constructing it
struct T {
}

fn main() -> i32 {
    var t: T = T { };
    var n: i32 = 0;
    if (n != 0) { return 1; }
    return 0;
}
