// mode: run
// exit: 3
// M4b B22 / ISS-675 #1: a bare generic struct literal in an unchecked
// position gets a fresh instantiation, solved by the field values.
struct Box(T: type) { v: T }

fn main() -> i32 {
    const b = Box { v: 3 };
    const i: i32 = b.v;
    return i;
}
