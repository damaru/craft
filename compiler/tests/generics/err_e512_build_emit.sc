// mode: compile
// expect: E512 line 6
// The generics stage must run in `safec build` too, not only in `check`:
// this generic body uses `<` on T with no constraint.
fn bad(T: type, a: T, b: T) -> bool {
    return a < b;
}
fn main() -> i32 {
    return 0;
}
