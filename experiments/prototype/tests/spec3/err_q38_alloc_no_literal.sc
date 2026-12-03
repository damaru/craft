// msg: omits own(T) field
// Q38: alloc_own of a type with an own(T) field and no literal
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    const s: own(Box) = alloc_own(Box);
    free(s);
}
