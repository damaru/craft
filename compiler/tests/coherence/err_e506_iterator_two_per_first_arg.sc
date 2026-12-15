// expect: E506 line 16
// q: Q95
// Iterator is determining on its first argument: at most one satisfaction may
// exist for a given iterated type, whatever item type it names.
struct It { i: i32 }

fn next_i32(self: mut(It)) -> Option(i32) {
    return Option.None;
}

fn next_u8(self: mut(It)) -> Option(u8) {
    return Option.None;
}

satisfy Iterator(It, i32) { const next = next_i32; }
satisfy Iterator(It, u8) { const next = next_u8; }
