// mode: run
// type_name: the diagnostic spelling, without the declaring unit.
use m = include("../../std/meta.sc");

struct Point {
    pub x: i32,
}

enum Shape {
    A,
}

comptime fn names() -> bool {
    return m.type_name(Point) == "Point" && m.type_name(Shape) == "Shape" &&
           m.type_name(u8) == "u8" && m.type_name([]u8) == "[]u8";
}

m.static_assert(names(), "type_name");

fn main() -> i32 {
    return 0;
}
