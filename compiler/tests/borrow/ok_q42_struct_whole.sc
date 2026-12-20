// mode: run
// exit: 4
// q: Q42
// Port of prototype q41/ok_q42_struct_whole.sc: a value struct with an own
// field moves as a whole to a by-value parameter and is released once.
struct Cell { v: i32 }
struct Box { c: own(Cell) }

fn eat(b: Box) -> i32 {
    return b.c.v;
}

fn main() -> i32 {
    var b: Box = Box { c: box(Cell { v: 0 }) };
    b.c.v = 4;
    return eat(b);
}
