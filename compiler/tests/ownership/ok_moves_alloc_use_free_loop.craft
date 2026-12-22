// mode: run
// q: Q41
// Port of prototype moves/ok_alloc_use_free_loop: each iteration declares a
// fresh owner, uses it and frees it.
struct Cell {
    v: i32,
}

fn main() -> i32 {
    var i: i32 = 0;
    while i < 3 {
        var b: own(Cell) = box(Cell { v: i });
        b.v = i;
        free(b);
        i = i + 1;
    }
    return 0;
}
