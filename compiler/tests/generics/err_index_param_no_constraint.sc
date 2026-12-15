// expect: E512 line 5
// q: Q106
// M4b B24: indexing a `TY_PARAM` with no `Index*` constraint is E512.
fn at(T: type, x: T, k: i32) -> i32 {
    return x[k];
}

fn main() -> i32 { return 0; }
