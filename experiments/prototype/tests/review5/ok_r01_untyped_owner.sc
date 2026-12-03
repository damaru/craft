// expect: ok
// R5-01 (spec 6.1, 10.3): an untyped owner that is freed once, with a borrow used only before the free, is accepted
struct Cell {
    v: i32,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c = alloc_own(Cell);
    c.v = 7;
    const r = &c;
    var x: i32 = r.v;
    free(c);
    if x != 7 {
        return 1;
    }
    return argc - 1;
}
