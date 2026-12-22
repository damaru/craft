// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011126-1.c
// tags: portable c89 needs-libc
// c-note: long long maps to c_longlong; the LL-suffixed limit 2147483648 is
// c-note: built from 2147483647 + 1 because literals above i32 range are
// c-note: rejected; global a becomes const.
extern "C" {
    fn abort() -> void;
}
const a: i32 = 1;

fn main() -> i32 {
    var s: c_longlong = a as c_longlong;
    if s < (0 as c_longlong) {
        s = (0 as c_longlong) - (2147483647 as c_longlong) - (1 as c_longlong);
    } else {
        s = 2147483647 as c_longlong;
    }
    if s < (0 as c_longlong) {
        abort();
    }
    return 0;
}
