// mode: run
// exit: 1
// q: Q37 Q41 Q124
// Port of prototype review6/ok_r01_borrow_dead_after_call.sc: the shared
// borrow argument is dead after the call, so the owner can be freed later.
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
    const r: i32 = rown(&c, mk());
    eat(c);
    return r;
}
