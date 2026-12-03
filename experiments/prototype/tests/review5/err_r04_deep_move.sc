// expect: E002
// R5-04 (spec 10.2, Q36): a field at depth two cannot be moved out; the move is E002 and so is the later use
struct Cell {
    v: i32,
}

struct Mid {
    c: own(Cell),
}

struct Top {
    b: Mid,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const t: own(Top) = alloc_own(Top { b: Mid { c: alloc_own(Cell) } });
    eat(t.b.c);
    t.b.c.v = 1;
    free(t);
    return 0;
}
