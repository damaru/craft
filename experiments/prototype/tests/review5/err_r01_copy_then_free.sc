// expect: E002
// R5-01 (spec 6.1, 10.2): const d = c moves c; freeing c after the move is E002
struct Cell {
    v: i32,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c = alloc_own(Cell);
    const d = c;
    free(c);
    free(d);
    return 0;
}
