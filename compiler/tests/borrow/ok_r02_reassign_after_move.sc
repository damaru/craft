// mode: run
// q: Q41 Q124
// Port of prototype review6/ok_r02_reassign_after_move.sc: after a move a
// `var` owner is reassigned and freed again without conflict.
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    eat(c);
    c = mk();
    free(c);
    return 0;
}
