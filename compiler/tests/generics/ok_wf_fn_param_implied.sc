// mode: run
// q: Q156
// ISS-683: a constrained type's `where` bounds are implied in any function
// whose parameter or return types mention it, just as in the type's own
// methods.  `fn bad(T: type, c: Cell(T))` needs no restated `where Copy(T)`
// (before ISS-683 this was E505).
struct Cell(T: type) where Copy(T) { v: T }

fn Cell(T: type).get(self: ref(Cell(T))) -> T {
    return self.v;
}

fn ok(T: type, c: Cell(T)) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
