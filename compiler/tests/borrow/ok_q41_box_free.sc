// mode: run
// q: Q41
// Port of prototype q41/ok_q41_box_free.sc: freeing an own(Box) releases its
// owned field recursively before the Box.
struct Cell { v: i32 }
struct Box { c: own(Cell) }

fn main() -> i32 {
    const b: own(Box) = box(Box { c: box(Cell { v: 0 }) });
    free(b);
    return 0;
}
