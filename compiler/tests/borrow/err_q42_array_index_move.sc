// q: Q42
// Port of prototype q41/err_q42_array_index_move.sc: an element of an array
// of own(T) cannot be moved out (Q42, E002); both attempts are reported.
// expect: E002 line 12 col 8
// expect: E002 line 13 col 8
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }

fn main() -> i32 {
    var a: [2]own(Cell) = [box(Cell { v: 0 }), box(Cell { v: 1 })];
    eat(a[0]);
    eat(a[0]);
    return 0;
}
