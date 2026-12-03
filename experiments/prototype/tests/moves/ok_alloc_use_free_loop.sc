// expect: ok
// S1: each iteration declares a fresh owner, uses it and frees it
struct Cell {
    v: i32,
}

fn main() -> void {
    var i: i32 = 0;
    while i < 3 {
        const b: own(Cell) = alloc_own(Cell);
        b.v = i;
        free(b);
        i = i + 1;
    }
}
