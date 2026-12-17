// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22379.c
// tags: portable c89 gcc-ext
// c-note: always_inline is dropped. Forward prototypes are not
// c-note: expressible (TI-16), so extract_entropy (defined before
// c-note: xfer_secondary_pool) inlines the xfer body, keeping the
// c-note: mutual recursion shape without a forward declaration.
// c-note: Unused __add_entropy_words/SHATransform declarations are
// c-note: dropped; __wake_up is the only used extern.
extern "C" {
    fn __wake_up() -> void;
}
fn add_entropy_words() -> void {
}
fn extract_entropy() -> void {
    extract_entropy();
    add_entropy_words();
    __wake_up();
}
fn xfer_secondary_pool() -> void {
    extract_entropy();
    add_entropy_words();
}
fn init_std_data() -> void {
    add_entropy_words();
}
fn rand_initialize() -> void {
    init_std_data();
}
