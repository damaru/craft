// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43791.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((always_inline)) is dropped (no layout or
// c-note: observable effect in check mode); K&R declarations int
// c-note: owner()/clear() gain explicit void parameters.
extern "C" {
    fn owner() -> c_int;
    fn clear() -> c_int;
}
fn fixup() -> void {
    clear();
}
fn slowtrylock() -> void {
    if (owner() != 0) {
        fixup();
    }
}
fn fasttrylock(slowfn: () -> void) -> void {
    slowfn();
}
fn trylock() -> void {
    fasttrylock(slowtrylock);
}
