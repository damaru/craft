// mode: run
// q: Q192 Q207
// `pragma(may_dangle(T))` on an `unsafe satisfy` of `Drop` is accepted; the
// drop body uses `unsafe`, so only the explicit pragma makes T may_dangle.
struct Box(T: type) { val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { unsafe { } }
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Box(T)) { const drop = box_drop; }
fn main() -> i32 { return 0; }
