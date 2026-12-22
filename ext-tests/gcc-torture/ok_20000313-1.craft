// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000313-1.c
// tags: portable c89 needs-libc
// c-note: unsigned negation is spelled 0 - x in c_uint, which wraps;
// c-note: pointer accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn buggy(param: ptr c_uint) -> c_uint {
    unsafe {
        var accu: c_uint = 0;
        var zero: c_uint = 0;
        var borrow: c_uint = 0;
        accu = (0 as c_uint) - *param;
        borrow = (0 as c_uint) - ((accu > zero) as c_uint);
        *param = *param + accu;
        return borrow;
    }
}
fn main() -> i32 {
    var param: c_uint = 1;
    var borrow: c_uint = buggy((&param) as ptr c_uint);
    if (param != 0) {
        abort();
    }
    if ((borrow + (1 as c_uint)) != 0) {
        abort();
    }
    return 0;
}
