// xfail: std/meta.sc does not declare `variants_of`; its result type `[]Variant` cannot be written while the front end rejects the needed declarations, so `m.variants_of` is E200
use m = include("../../std/meta.sc");

enum Shape {
    Dot,
    Circle(i32),
}

fn main() -> i32 {
    const n = m.variants_of(Shape).len;
    return 0;
}
