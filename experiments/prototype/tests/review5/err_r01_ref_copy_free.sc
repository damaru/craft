// expect: ref borrow initializer must be &NAME
// R5-01 (spec 10.4): q = r copies a borrow of s; freeing s while q is still used is E001
struct Cell {
    v: i32,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: own(Cell) = alloc_own(Cell);
    const r = &s;
    const q = r;
    free(s);
    var x: i32 = q.v;
    return x;
}
