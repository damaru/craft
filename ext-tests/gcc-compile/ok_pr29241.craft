// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr29241.c
// tags: portable c89 gcc-ext
// c-note: always_inline is dropped. void (*)(void) ip_fragment
// c-note: is an extern "C" fn taking a () -> void parameter.
extern "C" {
    fn ip_fragment(cb: () -> void) -> void;
}
fn ip_finish_output2() -> void {
}
fn ip_finish_output() -> void {
    ip_fragment(ip_finish_output2);
    ip_finish_output2();
}
fn ip_mc_output() -> void {
    ip_finish_output();
}
fn ip_output() -> void {
    ip_finish_output();
}
