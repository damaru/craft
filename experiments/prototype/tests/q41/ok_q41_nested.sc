// Q41: the release is recursive through own fields, through value structs, and through a
// struct that is itself an own field
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

struct Pair {
    x: Box,
    y: own(Box),
}

struct Top {
    p: own(Box),
    q: Pair,
}

fn main() -> void {
    const t: own(Top) = alloc_own(Top {
        p: alloc_own(Box { c: alloc_own(Cell) }),
        q: Pair { x: Box { c: alloc_own(Cell) }, y: alloc_own(Box { c: alloc_own(Cell) }) },
    });
    free(t);
}
