// mode: run
// q: Q41
// Port of prototype q41/ok_q41_nested.sc: recursive release through value
// structs and own fields of several nesting levels.
struct Cell { v: i32 }
struct Box { c: own(Cell) }
struct Pair { x: Box, y: own(Box) }
struct Top { p: own(Box), q: Pair }

fn main() -> i32 {
    const t: own(Top) = box(Top {
        p: box(Box { c: box(Cell { v: 0 }) }),
        q: Pair {
            x: Box { c: box(Cell { v: 1 }) },
            y: box(Box { c: box(Cell { v: 2 }) }),
        },
    });
    free(t);
    return 0;
}
