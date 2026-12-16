// expect: E505 line 21
// q: Q95
// ISS-681: the `out` parameter is still checked against the satisfaction; an
// expected result type that names a different out argument is E505, naming
// the requirement with its arguments.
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
    const r: u8 = get1(b, 0);
    return 0;
}
