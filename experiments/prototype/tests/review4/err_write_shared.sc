// expect: cannot assign to a field or element reached through a shared borrow
// spec 7.4, 10.4: writing through a shared borrow is rejected (check.c wording; unchanged by the rebinding fix)
struct Cell {
    v: i32,
}

fn main() -> void {
    const c: own(Cell) = alloc_own(Cell);
    var r: ref(Cell) = &c;
    r.v = 1;
    free(c);
}
