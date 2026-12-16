// expect: E505 line 11
// q: Q136
// ISS-682: `Plain(T)` excludes the borrow types: a `str` holds a lifetime, so
// an instantiation of a `where Plain(T)` bound at `str` is E505.
fn keep(T: type, x: T) -> T where Plain(T) {
    return x;
}

fn main() -> i32 {
    const s: str = "hi";
    const r: str = keep(str, s);
    return 0;
}
