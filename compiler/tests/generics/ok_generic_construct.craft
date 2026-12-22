// mode: run
// exit: 13
// M4b B22 / ISS-675 #1: constructing a generic struct value.  The head's
// parameters are instantiated: from the expected type (`Box { v: 3 }`
// checked against `Box(i32)`), from explicit head arguments
// (`Box(i32) { v: 4 }`), or as fresh variables unified at the use.
struct Box(T: type) { v: T }
struct Pair(A: type, B: type) { a: A, b: B }

fn wrap(T: type, x: T) -> Box(T) { return Box { v: x }; }
fn unwrap(T: type, b: Box(T)) -> T where Copy(T) { return b.v; }

fn main() -> i32 {
    const b: Box(i32) = Box { v: 3 };
    const w: Box(i32) = Box(i32) { v: 4 };
    const p: Pair(i32, bool) = Pair { a: 1, b: true };
    const r: Box(i32) = wrap(i32, 5);
    return unwrap(i32, r) + b.v + w.v + p.a;
}
