// expect: ok
// each call in the loop takes a fresh exclusive borrow of b whose last use is the call
struct Cell {
    v: i32,
}

fn bump(c: mut(Cell)) -> void {
    c.v = c.v + 1;
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    var i: i32 = 0;
    while i < 3 {
        bump(^b);
        i = i + 1;
    }
    free(b);
}

fn main() -> void {
    t();
}
