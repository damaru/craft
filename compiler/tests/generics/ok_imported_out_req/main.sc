// q: Q95
// ISS-681: `Peek(T, out Item)` is declared in lib.sc; its `out` mask is read
// back from the interface, so `get1(b, 0)` infers Item from the imported
// requirement's unique satisfaction with no type arguments written.
include("lib.sc");

struct Box { v: i32 }

fn box_peek(a: ref(Box)) -> i32 { return a.v; }
satisfy Peek(Box, i32) { const peek = box_peek; }

fn get1(T: type, I: type, x: T, keep: I) -> I where Peek(T, I) {
    return keep;
}

fn main() -> i32 {
    var b: Box = Box { v: 1 };
    const r: i32 = get1(b, 0);
    return r;
}
