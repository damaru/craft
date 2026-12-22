// mode: run
// exit: 7
// M4b B22: a generic function with its type argument omitted and inferred
// from a value argument (spec/generics.md §1, spec/type-inference.md §2).
fn id(T: type, x: T) -> T {
    return x;
}

fn same(T: type, a: T, b: T) -> bool where PartialEq(T) {
    return a == b;
}

fn main() -> i32 {
    const a: i32 = id(7);
    const b: bool = same(1, 2);
    return a;
}
