// mode: run
// q: Q156
// ISS-683: a return type that mentions a constrained type implies its `where`
// bounds: `-> Cell(T)` puts `Copy(T)` in scope, so the body can write
// `Cell(T)` without restating `where Copy(T)`.
struct Cell(T: type) where Copy(T) { v: T }

fn wrap(T: type, v: T) -> Cell(T) {
    return Cell(T) { v: v };
}

fn main() -> i32 {
    return 0;
}
