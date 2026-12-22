// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37125.c
// tags: portable c89 needs-libc
// c-note: static inline is dropped. The unsigned arithmetic with
// c-note: -9 is done in c_uint: neg9 is 0 - 9 in c_uint, and
// c-note: mod_rhs returns rhs cast to c_uint as the C conversion
// c-note: to unsigned int does.
extern "C" {
    fn abort() -> void;
}
fn mod_rhs(rhs: i32) -> c_uint {
    if (rhs == 0) {
        return 1 as c_uint;
    }
    return rhs as c_uint;
}
fn func_44(p_45: c_uint) -> void {
    var neg9: c_uint = (0 as c_uint) - (9 as c_uint);
    var prod: c_uint = p_45 * neg9;
    var rem: c_uint = prod % mod_rhs(-9);
    if (rem == (0 as c_uint)) {
        abort();
    }
}
fn main() -> i32 {
    func_44(2 as c_uint);
    return 0;
}
