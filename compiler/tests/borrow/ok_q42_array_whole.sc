// mode: run
// exit: 1
// q: Q42
// Port of prototype q41/ok_q42_array_whole.sc: an array of own(T) moves as a
// whole and the moved-to owner is released at scope end.
struct Cell { v: i32 }

fn main() -> i32 {
    var a: [2]own(Cell) = [box(Cell { v: 0 }), box(Cell { v: 1 })];
    const b: [2]own(Cell) = a;
    return b[1].v;
}
