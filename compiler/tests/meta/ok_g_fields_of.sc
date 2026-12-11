use m = include("../../std/meta.sc");

struct Point {
    pub x: i32,
    pub y: i32,
}

fn main() -> i32 {
    const n = m.fields_of(Point).len;
    return 0;
}
