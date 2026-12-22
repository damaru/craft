// expect: E300 line 13
// q: Q93
// An unqualified requirement operation is in scope only when no other name
// in scope has that spelling (Q93).  Here a plain `speak` is in scope, so
// `speak(x)` resolves to it and fails to unify `T` with `i32` (E300).  (The
// defect: the requirement's own operation is not reachable at all, even
// unqualified with no collision: E200.)
requirement Talk(T: type) { fn speak(self: ref(T)) -> i32; }

fn speak(x: i32) -> i32 { return x; }

fn f(T: type, x: T) -> i32 where Talk(T) {
    return speak(x);
}

fn main() -> i32 {
    return 0;
}
