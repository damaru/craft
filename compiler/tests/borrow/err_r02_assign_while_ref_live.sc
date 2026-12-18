// q: Q41 Q124
// Port of prototype review6/err_r02_assign_while_ref_live.sc: assigning to
// an owner while a shared loan of it is live and used afterwards conflicts
// at the old value's drop and at the write (E001 each).
// expect: E001 line 16 col 5
// expect: E001 line 16 col 5
struct Cell { v: i32 }

fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    var d: own(Cell) = mk();
    var r: ref(Cell) = &c;
    c = mk();
    const x: i32 = r.v;
    free(c);
    eat(d);
    return x;
}
