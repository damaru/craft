// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr45262.c
// tags: portable c89 needs-libc
// c-note: -x on c_uint is built as (0 - x) in c_uint arithmetic via
// c-note: an i32 intermediate (bit-identical); bool results are
// c-note: returned through if/else as 1/0; -1 arguments are
// c-note: (0 - 1) as c_uint.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint) -> i32 {
    var nx: c_uint = ((0 - (x as i32)) as c_uint);
    if ((x as i32) < 0) {
        return 1;
    }
    if ((nx as i32) < 0) {
        return 1;
    }
    return 0;
}
fn bar(x: c_uint) -> i32 {
    var nx: c_uint = ((0 - (x as i32)) as c_uint);
    if ((x >> 31) != (0 as c_uint)) {
        return 1;
    }
    if ((nx >> 31) != (0 as c_uint)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(1 as c_uint) != 1) {
        abort();
    }
    if (foo(0 as c_uint) != 0) {
        abort();
    }
    if (foo((0 - 1) as c_uint) != 1) {
        abort();
    }
    if (bar(1 as c_uint) != 1) {
        abort();
    }
    if (bar(0 as c_uint) != 0) {
        abort();
    }
    if (bar((0 - 1) as c_uint) != 1) {
        abort();
    }
    return 0;
}
