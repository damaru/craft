// expect: E505 line 6 col 1
// q: Q192 Q207
// `pragma(may_dangle(P))` applies only to a `Drop` satisfaction.
requirement Tag(T: type) { }
struct Box(T: type) { val: T }
pragma(may_dangle(T))
unsafe satisfy (T: type) Tag(Box(T)) { }
fn main() -> i32 { return 0; }
