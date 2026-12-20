// mode: run
// q: Q37 Q41 Q124
// Port of prototype review6/ok_r01_mut_then_free_after_call.sc: the
// exclusive borrow argument ends with the call, so freeing the owner after
// the call is accepted.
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
    const r: i32 = mown(^c, mk());
    eat(c);
    return r;
}
