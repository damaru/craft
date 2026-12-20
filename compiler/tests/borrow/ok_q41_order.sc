// mode: run
// q: Q41
// Port of prototype q41/ok_q41_order.sc: own fields are released in reverse
// declaration order (checked at runtime by the M6 emission; the borrow
// checker accepts the whole free).
struct Cell { v: i32 }
struct Pair { first: own(Cell), second: own(Cell) }

fn main() -> i32 {
    const p: own(Pair) = box(Pair {
        first: box(Cell { v: 0 }),
        second: box(Cell { v: 1 }),
    });
    free(p);
    return 0;
}
