// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20141022-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the ABORT macro (printf + __builtin_abort) becomes abort();
// c-note: __attribute__((noinline)) dropped; the mask 4294967291 is
// c-note: written -5, its i32 bit pattern; ternaries become if/else.
extern "C" {
    fn abort() -> void;
}
fn f(a: i32) -> i32 {
    var fem_key_src: i32 = 0;
    var d2930: i32 = a & -5;
    if (a == 6) {
        fem_key_src = 0;
    } else {
        fem_key_src = 15;
    }
    if (d2930 != 1) {
    } else {
        fem_key_src = 0;
    }
    return fem_key_src;
}
fn main() -> i32 {
    if (f(0) != 15) {
        abort();
    }
    if (f(1) != 0) {
        abort();
    }
    if (f(6) != 0) {
        abort();
    }
    if (f(5) != 0) {
        abort();
    }
    if (f(15) != 15) {
        abort();
    }
    return 0;
}
