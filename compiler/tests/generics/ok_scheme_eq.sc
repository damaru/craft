// q: Q99
// M4b B25: a private polymorphic function with omitted parameter types is
// generalised by the scheme; `==` becomes an inferred `PartialEq` constraint
// (spec/type-inference.md §5).
fn same(x, y) {
    return x == y;
}

fn main() -> i32 {
    const a: bool = same(1, 2);
    const b: bool = same(3, 4);
    return 0;
}
