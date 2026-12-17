// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990117-1.c
// tags: portable c89 needs-libc
// c-note: the bool result of tmp1 < tmp2 is returned as i32 0/1 via an
// c-note: if expression.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32, i: i32, j: i32) -> i32 {
    var tmp1: f64 = (x as f64) / (y as f64);
    var tmp2: f64 = (i as f64) / (j as f64);
    if (tmp1 < tmp2) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(2, 24, 3, 4) == 0) {
        abort();
    }
    return 0;
}
