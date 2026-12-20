// source: refs/c-testsuite/tests/single-exec/00203.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: long long constant test ok.
// c-note: SafeC has no integer suffixes and a bare literal takes its type
// from context, so the LL suffixes are dropped; the comparisons unify the
// literals with the c_longlong variable res
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var res: c_longlong = 0;
    if (res < -2147483648) {
        var r1: c_int = printf("Error: 0 < -2147483648\n");
        return 1;
    } else {
        if (2147483647 < res) {
            var r2: c_int = printf("Error: 2147483647 < 0\n");
            return 2;
        } else {
            var r3: c_int = printf("long long constant test ok.\n");
        }
    }
    return 0;
} }