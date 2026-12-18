// q: Q42 Q37
// Port of prototype q41/err_q42_deref_move.sc: moving a value out of a
// place reached through `*r` of a shared borrow is E002 (Q37/Q42).
// expect: E002 line 11 col 20
struct Cell { v: i32 }
struct Box { c: own(Cell) }

fn main() -> i32 {
    const b: own(Box) = box(Box { c: box(Cell { v: 0 }) });
    const r: ref(Box) = &b;
    const v: Box = *r;
    free(b);
    return v.c.v;
}
