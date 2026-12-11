// source: refs/c-testsuite/tests/single-exec/00080.c
// tags: portable c89
fn voidfn() -> void {
    return;
}
fn main() -> i32 {
    voidfn();
    return 0;
}
