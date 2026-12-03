// expect: E002
// R5-01 (spec 6.1, 10.3): an untyped owner declaration is an owner; the second free is E002
struct Cell {
    v: i32,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c = alloc_own(Cell);
    free(c);
    free(c);
    return 0;
}
