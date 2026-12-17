// expect: E505 line 7 col 19
// q: Q192 Q207
// A parameter in a `where` constraint of the satisfaction cannot dangle.
requirement Inspect(T: type) { fn inspect(self: ref(T)) -> i32; }
struct Box(T: type) { val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { }
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Box(T)) where Inspect(T) { const drop = box_drop; }
fn main() -> i32 { return 0; }
