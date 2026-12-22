// expect: E506 line 16
// q: Q95
// ISS-681: a user requirement with an `out` parameter is determining on its
// input tuple: two satisfactions for one input overlap even when their `out`
// arguments differ.
requirement Peek(T: type, out Item: type) {
    fn peek(a: ref(T)) -> Item;
}

struct Box { v: i32 }

fn box_i32(a: ref(Box)) -> i32 { return a.v; }
fn box_u8(a: ref(Box)) -> u8 { return 0; }

satisfy Peek(Box, i32) { const peek = box_i32; }
satisfy Peek(Box, u8) { const peek = box_u8; }
