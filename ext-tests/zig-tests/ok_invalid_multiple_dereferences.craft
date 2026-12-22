// source: refs/zig/test/errors/invalid_multiple_dereferences
// tags: portable zig
// c-note: box.* on non-pointer Box and box_ptr.*.* are Zig errors; valid field access box.field=1 kept
struct Box { field: i32 }
fn main() -> i32 {
    var box: Box = Box { field: 0 };
    box.field = 1;
    if (box.field != 1) { return 1; }
    return 0;
}
