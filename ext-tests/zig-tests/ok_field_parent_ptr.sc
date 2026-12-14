// source: refs/zig/test/behavior/field_parent_ptr.zig
// tags: portable zig
// c-note: @fieldParentPtr identity checks kept as field-pointer identity: first field address equals struct address, values preserved
struct C {
    a: bool,
    b: f32,
    d: i32
}

fn main() -> i32 {
    var c: C = C { a: false, b: 666.667, d: 0 };
    var pa: ptr bool = null;
    pa = (&c.a) as ptr bool;
    var pc: ptr C = null;
    pc = pa as ptr C;
    if ((pa as usize) != (pc as usize)) { return 1; }
    if (*pa) { return 1; }
    var c2: C = C { a: false, b: 666.667, d: 12345 };
    if (c2.b != 666.667) { return 1; }
    if (c2.d != 12345) { return 1; }
    return 0;
}
