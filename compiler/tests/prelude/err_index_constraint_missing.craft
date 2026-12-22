// expect: E512 line 7
// q: Q106
// Indexing an abstract T inside a generic body without the constraint that
// provides the operation is E512 (language §9.8, Requirement 21): the only
// operations on an abstract type are those of its constraints.
fn first(T: type, a: T) -> i32 {
    return a[0];
}

fn main() -> i32 {
    const a: [3]i32 = [1, 2, 3];
    return first([3]i32, a);
}
