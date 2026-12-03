// expect: error[E001]
// Q43: assigning to a live owner while a borrow of it is live is still E001
struct Cell {
    v: i32,
}

fn mk() -> own(Cell) {
    return alloc_own(Cell);
}

fn main() -> void {
    var c: own(Cell) = mk();
    const r: ref(Cell) = &c;
    c = mk();
    const x: i32 = r.v;
    free(c);
}
