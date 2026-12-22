// mode: run
// q: Q55
// Spec §11.4: gc(T) with a drop-free payload is accepted, as are shared borrows
// and reads of the handle.
fn ok(g: gc(i32)) -> i32 {
    const r: ref(i32) = &g;
    return *r + *g;
}

fn main() -> i32 {
    return 0;
}
