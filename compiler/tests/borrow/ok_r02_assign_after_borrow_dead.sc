// mode: run
// exit: 1
// q: Q41 Q124
// Port of prototype review6/ok_r02_assign_after_borrow_dead.sc: the shared
// loan of `c` is dead after its last read, so reassigning the owner is
// accepted (non-lexical liveness).
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: ref(Cell) = &c;
    const x: i32 = r.v;
    c = mk();
    eat(c);
    return x;
}
