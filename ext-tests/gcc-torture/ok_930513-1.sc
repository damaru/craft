// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930513-1.c
// tags: portable c89 needs-libc
// c-note: sprintf is declared in an extern "C" block; the variadic
// c-note: function-pointer parameter is spelled with the concrete
// c-note: (ptr c_char, ptr const c_char, f64) signature of the single
// c-note: call, and &sprintf is cast to it inside unsafe. The format
// c-note: literal becomes a [5]c_char array; buf accesses are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
}
var buf: [2]c_char = [0, 0];
fn f(fp: ptr ((ptr c_char, ptr const c_char, f64) -> c_int)) -> void {
    var fmt: [5]c_char = ['%' as c_char, '.' as c_char, '0' as c_char, 'f' as c_char, 0];
    unsafe {
        var r: c_int = (*fp)((&buf[0]) as ptr c_char, (&fmt[0]) as ptr const c_char, 5.0);
        if (r < 0) {
            abort();
        }
    }
}
fn main() -> i32 {
    unsafe {
        f((&sprintf) as ptr ((ptr c_char, ptr const c_char, f64) -> c_int));
        if (buf[0] != '5' as c_char || buf[1] != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
