// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041114-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: limits.h resolved by hand; the UINT_MAX test is spelled with
// c-note: the c_ulong maximum (0 - 1), which is equivalent here because
// c-note: the cast value is a c_uint and the vval <= 0 disjunct covers
// c-note: the equality case. The __OPTIMIZE__ branch is kept, so
// c-note: link_failure is defined; var is a keyword, so foo's parameter
// c-note: is renamed vval. volatile on v is dropped; reading v is unsafe.
extern "C" {
    fn abort() -> void;
}
var v: i32 = 0;
fn link_failure() -> void {
    abort();
}
fn foo(vval: i32) -> void {
    var big: c_ulong = ((vval - 1) as c_uint) as c_ulong;
    var umax: c_ulong = (0 as c_ulong) - (1 as c_ulong);
    if (vval > 0 && big >= umax) {
        link_failure();
    }
}
fn main() -> i32 {
    unsafe {
        var vv: i32 = v;
        foo(vv);
    }
    return 0;
}
