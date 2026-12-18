// q: Q41 Q124
// Port of prototype review6/err_r02_assign_while_mut_live.sc: assigning to
// a live owner drops its old value and writes the new one; while a mutable
// loan `m` of the owner is live and used later, both actions are E001.
// expect: E001 line 15 col 5
// expect: E001 line 15 col 5
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    const m: mut(Cell) = ^c;
    c = mk();
    m.v = 3;
    free(c);
    return 0;
}
