// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr86637-1.c
// tags: portable c89
// c-note: zb is a var parameter (the loop assigns it).
fn en() -> void {
}
fn n4(var zb: i32) -> void {
    while (zb < 1) {
        zb += 1;
    }
}
