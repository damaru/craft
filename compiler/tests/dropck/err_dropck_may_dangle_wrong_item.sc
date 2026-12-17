// expect: E206 line 5 col 1
// q: Q111 Q207
// `may_dangle` is an item pragma on a `satisfy` only (Q111 placement error).
struct Box(T: type) { val: T }
pragma(may_dangle(Box))
fn main() -> i32 { return 0; }
