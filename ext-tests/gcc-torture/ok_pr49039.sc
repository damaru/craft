// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49039.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; -2U is built as
// c-note: (0 - 2) as c_uint (large unsigned literals hit the
// c-note: checker range); ternaries become if/else; cnt is a var
// c-note: global incremented inside unsafe.
var cnt: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint, y: c_uint) -> void {
    var m2: c_uint = (0 - 2) as c_uint;
    if (x == (1 as c_uint)) {
        return;
    }
    if (y == m2) {
        return;
    }
    var minv: c_uint = x;
    if (y < x) {
        minv = y;
    }
    var maxv: c_uint = x;
    if (y > x) {
        maxv = y;
    }
    unsafe {
        if (minv == (1 as c_uint)) {
            cnt += 1;
        }
        if (maxv == m2) {
            cnt += 1;
        }
    }
}
fn main() -> i32 {
    foo((0 - 2) as c_uint, 1 as c_uint);
    unsafe {
        if (cnt != 2) {
            abort();
        }
    }
    return 0;
}
