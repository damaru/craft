// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85095.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; __builtin_add_overflow is
// c-note: rewritten as wrapped unsigned addition with overflow flag
// c-note: (result < first operand). -NUL is spelled (0 as T) - N and
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn f1(var a: c_ulong, b: c_ulong) -> c_ulong {
    var i: c_ulong = 0 as c_ulong;
    var r: c_ulong = a + b;
    if (r < a) {
        i = 1 as c_ulong;
    }
    a = r;
    return a + i;
}
fn f2(var a: c_ulong, b: c_ulong) -> c_ulong {
    var i: c_ulong = 0 as c_ulong;
    var r: c_ulong = a + b;
    if (r < a) {
        i = 1 as c_ulong;
    }
    a = r;
    return a - i;
}
fn f3(var a: c_uint, b: c_uint) -> c_ulong {
    var i: c_uint = 0 as c_uint;
    var r: c_uint = a + b;
    if (r < a) {
        i = 1 as c_uint;
    }
    a = r;
    return (a + i) as c_ulong;
}
fn f4(var a: c_uint, b: c_uint) -> c_ulong {
    var i: c_uint = 0 as c_uint;
    var r: c_uint = a + b;
    if (r < a) {
        i = 1 as c_uint;
    }
    a = r;
    return (a - i) as c_ulong;
}
fn main() -> i32 {
    if (f1(16 as c_ulong, (0 as c_ulong) - 18) != (0 as c_ulong) - 2
        || f1(16 as c_ulong, (0 as c_ulong) - 17) != (0 as c_ulong) - 1
        || f1(16 as c_ulong, (0 as c_ulong) - 16) != 1 as c_ulong
        || f1(16 as c_ulong, (0 as c_ulong) - 15) != 2 as c_ulong
        || f2(24 as c_ulong, (0 as c_ulong) - 26) != (0 as c_ulong) - 2
        || f2(24 as c_ulong, (0 as c_ulong) - 25) != (0 as c_ulong) - 1
        || f2(24 as c_ulong, (0 as c_ulong) - 24) != (0 as c_ulong) - 1
        || f2(24 as c_ulong, (0 as c_ulong) - 23) != 0 as c_ulong
        || f3(32 as c_uint, (0 as c_uint) - 34) != (((0 as c_uint) - 2) as c_ulong)
        || f3(32 as c_uint, (0 as c_uint) - 33) != (((0 as c_uint) - 1) as c_ulong)
        || f3(32 as c_uint, (0 as c_uint) - 32) != 1 as c_ulong
        || f3(32 as c_uint, (0 as c_uint) - 31) != 2 as c_ulong
        || f4(35 as c_uint, (0 as c_uint) - 37) != (((0 as c_uint) - 2) as c_ulong)
        || f4(35 as c_uint, (0 as c_uint) - 36) != (((0 as c_uint) - 1) as c_ulong)
        || f4(35 as c_uint, (0 as c_uint) - 35) != (((0 as c_uint) - 1) as c_ulong)
        || f4(35 as c_uint, (0 as c_uint) - 34) != 0 as c_ulong) {
        abort();
    }
    return 0;
}
