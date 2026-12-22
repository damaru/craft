// expect: E505 line 7 col 19
// q: Q192 Q207
// `pragma(may_dangle)` names type parameters only; a lifetime parameter is
// always used on drop.
struct Box(a: lifetime, T: type) { r: ref(a, T) }
fn box_drop(a: lifetime, T: type, self: mut(Box(a, T))) -> void { }
pragma(may_dangle(a))
unsafe satisfy (a: lifetime, T: type) Drop(Box(a, T)) { const drop = box_drop; }
fn main() -> i32 { return 0; }
