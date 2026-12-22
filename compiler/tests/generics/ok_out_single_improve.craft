// q: Q95
// ISS-681: a user-defined requirement with an `out` parameter is determining
// on its input tuple.  `requirement Peek(T: type, out Item: type)` lets the
// call `get1(b, 0)` infer both T (from `b`) and Item (from Peek's unique
// satisfaction), with no type arguments written.
requirement Peek(T: type, out Item: type) {
    fn peek(a: ref(T)) -> Item;
}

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
