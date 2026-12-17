// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930529-1.c
// tags: portable c89 needs-libc
// c-note: the -fwrapv harness flag is dropped (SafeC integer arithmetic
// c-note: already wraps modulo 2^n); the unsigned bound
// c-note: ((unsigned) ~0 >> 1) + 3 is spelled as c_uint arithmetic on
// c-note: 2147483647 so the loop end matches C unsigned comparison.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn dd(x: i32, d: i32) -> i32 {
    return x / d;
}
fn main() -> i32 {
    var i: i32 = 0;
    var hi: i32 = 2147483647;
    var limu: c_uint = (hi as c_uint) + (3 as c_uint);
    i = 0 - 3;
    while (i <= 3) {
        if (dd(i, 1) != i / 1) {
            abort();
        }
        if (dd(i, 2) != i / 2) {
            abort();
        }
        if (dd(i, 3) != i / 3) {
            abort();
        }
        if (dd(i, 4) != i / 4) {
            abort();
        }
        if (dd(i, 5) != i / 5) {
            abort();
        }
        if (dd(i, 6) != i / 6) {
            abort();
        }
        if (dd(i, 7) != i / 7) {
            abort();
        }
        if (dd(i, 8) != i / 8) {
            abort();
        }
        i += 1;
    }
    i = hi - 3;
    while ((i as c_uint) <= limu) {
        if (dd(i, 1) != i / 1) {
            abort();
        }
        if (dd(i, 2) != i / 2) {
            abort();
        }
        if (dd(i, 3) != i / 3) {
            abort();
        }
        if (dd(i, 4) != i / 4) {
            abort();
        }
        if (dd(i, 5) != i / 5) {
            abort();
        }
        if (dd(i, 6) != i / 6) {
            abort();
        }
        if (dd(i, 7) != i / 7) {
            abort();
        }
        if (dd(i, 8) != i / 8) {
            abort();
        }
        i += 1;
    }
    exit(0);
    return 0;
}
