// expect: ref borrow initializer must be &NAME
// R5-01 (spec 10.4): a borrow of a field, held in an untyped declaration, must not outlive a free of the owner
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    const r = &s.c;
    free(s);
    var x: i32 = r.v;
    return x;
}
