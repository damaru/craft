// mode: run
// kind_of over a struct, a plain enum, a tagged enum, a primitive and a slice.
use m = include("../../std/meta.sc");

struct Point {
    pub x: i32,
}

enum Kind {
    A,
    B,
}

enum Tagged {
    A(i32),
    B,
}

comptime fn kinds() -> bool {
    return m.kind_of(Point) == m.TypeKind.Struct &&
           m.kind_of(Kind) == m.TypeKind.PlainEnum &&
           m.kind_of(Tagged) == m.TypeKind.TaggedEnum &&
           m.kind_of(i32) == m.TypeKind.Int &&
           m.kind_of([]u8) == m.TypeKind.Slice;
}

m.static_assert(kinds(), "kind_of");

fn main() -> i32 {
    return 0;
}
