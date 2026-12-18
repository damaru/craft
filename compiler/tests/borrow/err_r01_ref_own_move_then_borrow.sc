// q: Q37 Q41 Q81 Q124
// Port of prototype review6/err_r01_ref_own_move_then_borrow.sc: `&c` is
// passed as the first argument and remains live through the call, so moving
// `c` as the second argument is E001.
// expect: E001 line 19 col 24
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn rown(r: ref(Cell), o: own(Cell)) -> i32 {
    const v: i32 = r.v;
    eat(o);
    return v;
}

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: i32 = rown(&c, c);
    return r;
}
