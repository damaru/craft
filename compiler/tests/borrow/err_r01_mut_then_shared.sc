// q: Q37 Q41 Q81 Q124
// Port of prototype review6/err_r01_mut_then_shared.sc: a user-written `^c`
// is active as soon as it is formed, so the later shared borrow `&c` in the
// same call conflicts with it (E001).
// expect: E001 line 18 col 29
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn mref(r: mut(Cell), s: ref(Cell)) -> i32 {
    r.v = s.v;
    return 0;
}

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: i32 = mref(^c, &c);
    return r;
}
