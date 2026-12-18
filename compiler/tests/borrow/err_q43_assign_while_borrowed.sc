// q: Q43 Q124
// Port of prototype q41/err_q43_assign_while_borrowed.sc: assigning to a
// live owner while a shared borrow of it is live and used later is E001 at
// the old value's drop and at the write.
// expect: E001 line 14 col 5
// expect: E001 line 14 col 5
struct Cell { v: i32 }

fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: ref(Cell) = &c;
    c = mk();
    const x: i32 = r.v;
    free(c);
    return x;
}
