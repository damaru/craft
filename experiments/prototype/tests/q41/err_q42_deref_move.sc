// expect: E002
// Q42 (R6-03): a value struct with an own field cannot be moved out of a place reached through *p
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    const b: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    const r: ref(Box) = &b;
    const v: Box = *r;
    free(b);
}
