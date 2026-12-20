// mode: run
// q: Q43 Q41
// Port of prototype q41/ok_q43_reassign_drop.sc: assigning a live owner
// drops the old value first; the new value is then released once.
struct Cell { v: i32 }

fn mk() -> own(Cell) { return box(Cell { v: 1 }); }
fn eat(c: own(Cell)) -> void { free(c); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    c = mk();
    eat(c);
    return 0;
}
