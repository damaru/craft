// variants_of: variants in declaration order, with payload arity.
use m = include("../../std/meta.sc");

enum Shape {
    Dot,
    Circle(i32),
}

comptime fn variants_ok() -> bool {
    const vs = m.variants_of(Shape);
    return vs.len == 2 && vs[0].name == "Dot" && vs[1].name == "Circle" &&
           vs[0].payload.len == 0 && vs[1].payload.len == 1;
}

m.static_assert(variants_ok(), "variants_of(Shape)");

fn main() -> i32 {
    var n: usize = m.variants_of(Shape).len;
    if n != 2 {
        return 1;
    }
    return 0;
}
