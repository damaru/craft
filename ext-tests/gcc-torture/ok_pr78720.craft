// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78720.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ annotations dropped; signed char parameter is
// c_schar; ternaries become if/else returning c_long.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_schar) -> c_long {
    if (x < 0 as c_schar) {
        return 524288 as c_long;
    } else {
        return 0 as c_long;
    }
}
fn bar(x: c_schar) -> c_long {
    if (x < 0 as c_schar) {
        return 128 as c_long;
    } else {
        return 0 as c_long;
    }
}
fn baz(x: c_schar) -> c_long {
    if (x < 0 as c_schar) {
        return 32 as c_long;
    } else {
        return 0 as c_long;
    }
}
fn main() -> i32 {
    if (foo((0 - 1) as c_schar) != 524288 as c_long || bar((0 - 1) as c_schar) != 128 as c_long || baz((0 - 1) as c_schar) != 32 as c_long || foo(0 as c_schar) != 0 as c_long || bar(0 as c_schar) != 0 as c_long || baz(0 as c_schar) != 0 as c_long || foo(31 as c_schar) != 0 as c_long || bar(31 as c_schar) != 0 as c_long || baz(31 as c_schar) != 0 as c_long) {
        abort();
    }
    return 0;
}
