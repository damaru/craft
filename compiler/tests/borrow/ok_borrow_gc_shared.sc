// mode: run
// q: Q122
// The permitted gc operations: a shared borrow `&g` and a read `*g`.
fn f(g: gc(i32)) -> i32 {
    const r: ref(i32) = &g;
    return *r + *g;
}
fn main() -> i32 { return 0; }
