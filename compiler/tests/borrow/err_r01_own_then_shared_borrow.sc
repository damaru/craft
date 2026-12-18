// q: Q37 Q41 Q81 Q124
// Port of prototype review6/err_r01_own_then_shared_borrow.sc: the shared
// borrow argument `&c` is live for the call, and the call's move of `c` into
// the by-value parameter conflicts with that loan (E001, §10.4 matrix; the
// call's own move is at the call terminator, after argument evaluation, Q81).
// expect: E001 line 19 col 26
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn ownref(o: own(Cell), r: ref(Cell)) -> i32 {
    eat(o);
    return r.v;
}

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: i32 = ownref(c, &c);
    return r;
}
