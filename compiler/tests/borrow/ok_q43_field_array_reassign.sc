// q: Q43 Q41
// Port of prototype q41/ok_q43_field_array_reassign.sc: a field or element
// of a live owner is an owner place too; assigning a fresh value drops the
// old one and is accepted.
struct Cell { v: i32 }
struct Box { c: own(Cell) }

fn main() -> i32 {
    var b: own(Box) = box(Box { c: box(Cell { v: 0 }) });
    b.c = box(Cell { v: 1 });
    var a: [2]own(Cell) = [box(Cell { v: 0 }), box(Cell { v: 1 })];
    a[1] = box(Cell { v: 2 });
    free(b);
    return 0;
}
