// R2-1: a signature may name an item declared later in the unit, and
// resolution is by pass, not by source position.
fn takes(x: Later) -> i32 { return x.a; }
struct Later { a: i32 }
fn main() -> i32 { return takes(Later { a: 1 }); }
