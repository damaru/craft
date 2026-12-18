// q: Q42
// Port of prototype q41/err_q42_value_copy_use.sc: a value struct with an
// own field moves as a whole; after the move the source cannot be used (E002).
// expect: E002 line 11 col 8
struct Cell { v: i32 }
struct Box { c: own(Cell) }

fn main() -> i32 {
    var b: Box = Box { c: box(Cell { v: 0 }) };
    const b3: Box = b;
    b.c.v = 1;
    return b3.c.v;
}
