// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-9.c
// tags: portable c89 needs-libc
// c-note: the C function named false is renamed false_fn (false is a
// c-note: SafeC literal); its integer result is tested as != 0; the
// c-note: (argc, argv) main signature is kept with argv unused.
extern "C" {
    fn abort() -> void;
}
fn false_fn() -> i32 {
    return 0;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var count: i32 = 0;
    while (false_fn() != 0 || count < -123) {
        count += 1;
    }
    if (count != 0) {
        abort();
    }
    return 0;
}
