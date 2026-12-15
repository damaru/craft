// expect: E601 line 9
// `error(...)` inside a `comptime fn` body is E601 at the call, and the compiled
// trace names the frames: the note at the call in `@checked` says
// `in @check_size`, the one at the call in `main` says `in @checked`.
// The spur line is the one the compiler prints; the runner compares the
// code and the line, so the note text is documented here, not asserted.
comptime fn check_size(n: i32) -> i32 {
    if (n > 100) {
        return error("size too large");
    }
    return n;
}
comptime fn checked(n: i32) -> i32 {
    return check_size(n);
}
fn main() -> i32 {
    const S: i32 = checked(1000);
    return S;
}
