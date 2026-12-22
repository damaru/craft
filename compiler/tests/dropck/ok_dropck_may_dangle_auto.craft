// mode: run
// q: Q192 Q207
// A type parameter in no `where` constraint whose bound `drop` body has no
// `unsafe` block is automatically may_dangle.
struct Box(T: type) { val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { }
satisfy (T: type) Drop(Box(T)) { const drop = box_drop; }
fn main() -> i32 { return 0; }
