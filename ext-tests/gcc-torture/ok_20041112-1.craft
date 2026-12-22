// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041112-1.c
// tags: portable c89 needs-libc
// c-note: size_t is usize; the (void *)(size_t)-1 sentinel is built by an
// c-note: integer-to-pointer cast inside unsafe; global is renamed
// c-note: global_v and its accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var global_v: i32 = 0;
fn foo(p: i32) -> ptr void {
    if (p == 0) {
        unsafe {
            global_v += 1;
            return (&global_v) as ptr void;
        }
    }
    unsafe {
        var s: ptr void = (-1 as isize) as ptr void;
        return s;
    }
}
fn bar() -> i32 {
    var p: ptr void = null;
    unsafe {
        var gv: i32 = global_v;
        p = foo(gv);
        var s: ptr void = (-1 as isize) as ptr void;
        if (p != s) {
            return 1;
        }
        global_v += 1;
        return 0;
    }
}
fn main() -> i32 {
    unsafe {
        global_v = 1;
    }
    if (bar() != 0) {
        abort();
    }
    return 0;
}
