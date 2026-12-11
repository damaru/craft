use m = include("../../std/meta.sc");

enum Shape {
    Dot,
    Circle(i32),
}

fn main() -> i32 {
    const n = m.variants_of(Shape).len;
    return 0;
}
