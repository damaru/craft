// expect: E207 line 7 col 1
// q: Q111 Q207
// A pragma written twice for one target is an error.
struct Box(T: type) { val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { }
pragma(may_dangle(T))
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Box(T)) { const drop = box_drop; }
fn main() -> i32 { return 0; }
