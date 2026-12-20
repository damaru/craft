// mode: run
// q: Q192 Q207
// The bound drop may be a method of the type; the compiler finds its body.
struct Box(T: type) { val: T }
fn Box(T: type).finish(self: ^Box(T)) -> void { }
satisfy (T: type) Drop(Box(T)) { const drop = Box(T).finish; }
fn main() -> i32 { return 0; }
