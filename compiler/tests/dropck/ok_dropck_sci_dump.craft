// dump: sci
// q: Q192 Q207
// The interface records the may_dangle bitmask of a Drop satisfaction.
struct Box(T: type) { val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { unsafe { } }
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Box(T)) { const drop = box_drop; }
fn main() -> i32 { return 0; }
