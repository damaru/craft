// expect: E505 line 10
// M4b B24: assigning an element of a type that satisfies `Index` but not
// `IndexSet` is E505.
struct Box { x: i32 }

fn box_has(self: ref(Box), k: i32) -> bool { return k == 0; }
fn box_get(self: ref(Box), k: i32) -> i32 { return self.x; }
satisfy Index(Box, i32, i32) { const has = box_has; const get = box_get; }

fn write(b: mut(Box)) -> void { b[0] = 5; }

fn main() -> i32 { return 0; }
