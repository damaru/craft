// expect: E505 line 6 col 1
// q: Q192 Q207
// `pragma(may_dangle(P))` requires an `unsafe satisfy`.
struct Box(T: type) { val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { }
pragma(may_dangle(T))
satisfy (T: type) Drop(Box(T)) { const drop = box_drop; }
fn main() -> i32 { return 0; }
