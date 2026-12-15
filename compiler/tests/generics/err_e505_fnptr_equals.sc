// expect: E505 line 18
// q: Q136
// A capture-free function value keeps the built-in `==` and has no
// `PartialEq`: `where PartialEq(T)` with a function type is E505.
type F = (i32, i32) -> i32;

fn add(a: i32, b: i32) -> i32 {
    return a + b;
}

fn eqv(T: type, a: T, b: T) -> bool where PartialEq(T) {
    return a == b;
}

fn main() -> i32 {
    var f: F = add;
    var g: F = add;
    var r: bool = eqv(F, f, g);
    return 0;
}
