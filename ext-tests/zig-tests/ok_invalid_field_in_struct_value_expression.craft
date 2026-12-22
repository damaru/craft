// source: refs/zig/test/errors/invalid_field_in_struct_value_expression
// tags: portable zig
// c-note: struct literals with nonexistent fields .foo/.field_3/.abc are Zig errors; valid struct construction kept, bad fields dropped with this note
struct A { x: i32, y: i32, z: i32 }
struct Object { field_1: c_uint, field_2: c_uint }
fn main() -> i32 {
    var a: A = A { z: 4, y: 2, x: 0 };
    if (a.z != 4) { return 1; }
    if (a.y != 2) { return 1; }
    var o: Object = Object { field_1: 123, field_2: 0 };
    if (o.field_1 != 123) { return 1; }
    return 0;
}
