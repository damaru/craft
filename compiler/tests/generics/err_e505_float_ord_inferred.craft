// expect: E505 line 7
// q: Q109 Q94
// M4b B31 CB-1 / ISS-677: a `where` predicate whose argument is still an
// inference variable at the call (the float literal) is re-solved by B08's
// OB_REQ handler once inference binds it; f64 never satisfies Ord.
fn cmp(T: type, a: T, b: T) -> bool where Ord(T) { return a < b; }
fn main() -> i32 { const r: bool = cmp(1.5, 2.5); return 0; }
