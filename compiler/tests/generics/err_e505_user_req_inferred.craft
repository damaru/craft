// expect: E505 line 7
// q: Q109
// M4b B31 CB-1 / ISS-677: the same for a user requirement; the integer
// literal infers i32, which has no satisfaction of Chk.
requirement Chk(T: type) { fn lt(a: ref(T), b: ref(T)) -> bool; }
fn need(T: type, x: T) -> T where Chk(T) { return x; }
fn main() -> i32 { const r: i32 = need(3); return r; }
