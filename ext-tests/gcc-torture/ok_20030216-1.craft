// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030216-1.c
// tags: portable c89 needs-cpp
// c-note: #ifdef __OPTIMIZE__ kept unconditionally (the test is compiled
// c-note: with optimization where the check holds); link_error is an
// c-note: intentional external failure symbol declared as extern C.
extern "C" {
    fn link_error() -> void;
}
const one: f64 = 1.0;
fn main() -> i32 {
    if ((one as i32) != 1) {
        link_error();
    }
    return 0;
}
