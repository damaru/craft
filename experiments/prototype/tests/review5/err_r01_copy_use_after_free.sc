// expect: E002
// R5-01 (spec 6.1, 10.2, 10.3): an owner copied through an untyped declaration is freed; its use after the free is E002
struct Cell {
    v: i32,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c = alloc_own(Cell);
    const d = c;
    free(d);
    d.v = 1;
    return 0;
}
