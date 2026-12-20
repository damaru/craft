// mode: run
// q: Q122 Q55
// §10.4/§11.4: the permitted gc operation is the shared borrow `&g` (and a
// read through it); `^g` in safe code is E001 (err_gc_excl_e001.sc).
fn read_shared(g: gc(i32)) -> i32 {
    const r: ref(i32) = &g;
    return *r + *g;
}
fn main() -> i32 { return 0; }
