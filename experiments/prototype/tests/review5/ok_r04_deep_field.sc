// expect: ok
// R5-04 (spec 10.2): reads and writes through a depth-two own field are accepted; the owner is freed once
struct Cell {
    v: i32,
}

struct Mid {
    c: own(Cell),
}

struct Top {
    b: Mid,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const t: own(Top) = alloc_own(Top { b: Mid { c: alloc_own(Cell) } });
    t.b.c.v = 5;
    var x: i32 = t.b.c.v;
    free(t);
    if x != 5 {
        return 1;
    }
    return argc - 1;
}
