// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr104839.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attributes and the volatile on s are dropped;
// c-note: short spells c_short and long spells c_long.
extern "C" {
    fn abort() -> void;
}
fn foo_fn() -> c_short {
    return (0 as c_short) - 1;
}
fn bar_fn() -> i32 {
    var i: c_short = foo_fn();
    if ((i as i32) == -2) {
        return 2;
    }
    var k: c_long = i as c_long;
    var j: i32 = -1;
    var s: c_long = 300 as c_long;
    if (k < (0 as c_long)) {
        k = k + s;
        if (k < (0 as c_long)) {
            j = 0;
        }
    } else if (k >= s) {
        j = 0;
    }
    if (j != -1) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (bar_fn() != 0) {
        abort();
    }
    return 0;
}
