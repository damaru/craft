// q: Q37 Q41 Q81 Q124
// Port of prototype review6/err_r01_mut_own_move_then_borrow.sc: the first
// call argument forms the exclusive borrow `^c`; the second argument then
// moves `c` while that mutable loan is live, which is E001.
// expect: E001 line 19 col 24
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn mown(r: mut(Cell), o: own(Cell)) -> i32 {
    eat(o);
    r.v = 1;
    return 0;
}

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: i32 = mown(^c, c);
    return r;
}
