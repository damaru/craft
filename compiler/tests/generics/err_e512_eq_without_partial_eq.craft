// expect: E512 line 6
// q: Q99
// `==` on an abstract `T` needs `PartialEq(T)` (or a prerequisite that
// implies it) in scope; without it E512.
fn same(T: type, a: T, b: T) -> bool {
    return a == b;
}

fn main() -> i32 {
    return 0;
}
