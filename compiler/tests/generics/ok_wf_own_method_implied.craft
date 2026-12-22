// mode: run
// q: Q156
// Implied bounds hold inside the type's own methods: `Cell(T)`'s `where
// Copy(T)` is available in the method, which needs no restated constraint.
struct Cell(T: type) where Copy(T) { v: T }

fn Cell(T: type).get(self: ref(Cell(T))) -> T {
    return self.v;
}

fn main() -> i32 {
    return 0;
}
