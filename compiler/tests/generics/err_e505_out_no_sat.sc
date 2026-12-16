// expect: E505 line 22
// q: Q95
// ISS-681: a call of a function constrained by a user determining requirement
// with an input type that satisfies nothing is E505, naming the requirement
// with the arguments.
requirement Peek(T: type, out Item: type) {
    fn peek(a: ref(T)) -> Item;
}

struct Box { v: i32 }
struct Other { v: i32 }

fn box_peek(a: ref(Box)) -> i32 { return a.v; }
satisfy Peek(Box, i32) { const peek = box_peek; }

fn get1(T: type, I: type, x: T, keep: I) -> I where Peek(T, I) {
    return keep;
}

fn main() -> i32 {
    var o: Other = Other { v: 1 };
    const r: i32 = get1(o, 0);
    return r;
}
