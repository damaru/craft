// expect: E505 line 15
// q: Q136
// `ptr(T)` keeps the built-in `==` and has no `PartialEq` satisfaction, so
// `where PartialEq(T)` with `ptr(i32)` is E505 (generics.md §4, Q136).
type PI = ptr(i32);

fn eqv(T: type, a: T, b: T) -> bool where PartialEq(T) {
    return a == b;
}

fn main() -> i32 {
    var a: [4]i32 = [0, 0, 0, 0];
    var p: ptr(i32) = raw_ptr(a);
    var q: ptr(i32) = raw_ptr(a);
    var r: bool = eqv(PI, p, q);
    return 0;
}
