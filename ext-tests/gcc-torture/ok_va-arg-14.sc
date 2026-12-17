// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-14.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_copy/va_arg have no SafeC equivalent
// c-note: (and a va_list-typed parameter cannot be copied the C way),
// c-note: so vat takes the sole variadic int (1 from main) concretely;
// c-note: the global/local/param va_list copies become plain i32
// c-note: copies (local, global gval, p2) and every va_arg == 1 check
// c-note: is kept, including the restarted second phase. The global
// c-note: is accessed inside unsafe.
var gval: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn vat(param: i32) -> void {
    var local: i32 = param;
    var p2: i32 = param;
    unsafe {
        gval = local;
    }
    if (local != 1) {
        abort();
    }
    unsafe {
        if (gval != 1) {
            abort();
        }
        if (p2 != 1) {
            abort();
        }
    }
    var local2: i32 = p2;
    var gval2: i32 = 0;
    unsafe {
        gval2 = gval;
    }
    if (local2 != 1) {
        abort();
    }
    if (gval2 != 1) {
        abort();
    }
    if (p2 != 1) {
        abort();
    }
    return;
}
fn main() -> i32 {
    vat(1);
    exit(0);
    return 0;
}
