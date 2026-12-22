// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64255.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped;
// c-note: __builtin_abort becomes abort; the absolute-value
// c-note: expression is recomputed as in C.
extern "C" {
    fn abort() -> void;
}
fn bar_fn(i: c_long, j: c_ulong) -> void {
    if (i != (1 as c_long) || j != (1 as c_ulong)) {
        abort();
    }
}
fn foo_fn(i: c_long) -> void {
    if ((i == (0 as c_long))) {
        return;
    }
    var j: c_ulong = if ((i >= (0 as c_long))) { (i as c_ulong) } else { ((0 as c_ulong) - (i as c_ulong)) };
    var j2: c_ulong = if ((i >= (0 as c_long))) { (i as c_ulong) } else { ((0 as c_ulong) - (i as c_ulong)) };
    if (j2 != j) {
        abort();
    }
    bar_fn(i, j);
}
fn main() -> i32 {
    foo_fn(1 as c_long);
    return 0;
}
