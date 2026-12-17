// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/printf-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the test(ret, args...) macro is expanded by hand at each
// c-note: use: printf(args) once discarded, then again checked
// c-note: against ret. printf comes from the cinclude stdio.h table.
use io = cinclude("stdio.h");
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var r: c_int = 0 as c_int;
    r = io.printf("hello");
    r = io.printf("hello");
    if (r != (5 as c_int)) {
        abort();
    }
    r = io.printf("hello\n");
    r = io.printf("hello\n");
    if (r != (6 as c_int)) {
        abort();
    }
    r = io.printf("a");
    r = io.printf("a");
    if (r != (1 as c_int)) {
        abort();
    }
    r = io.printf("");
    r = io.printf("");
    if (r != (0 as c_int)) {
        abort();
    }
    r = io.printf("%s", "hello");
    r = io.printf("%s", "hello");
    if (r != (5 as c_int)) {
        abort();
    }
    r = io.printf("%s", "hello\n");
    r = io.printf("%s", "hello\n");
    if (r != (6 as c_int)) {
        abort();
    }
    r = io.printf("%s", "a");
    r = io.printf("%s", "a");
    if (r != (1 as c_int)) {
        abort();
    }
    r = io.printf("%s", "");
    r = io.printf("%s", "");
    if (r != (0 as c_int)) {
        abort();
    }
    r = io.printf("%c", 'x' as c_int);
    r = io.printf("%c", 'x' as c_int);
    if (r != (1 as c_int)) {
        abort();
    }
    r = io.printf("%s\n", "hello\n");
    r = io.printf("%s\n", "hello\n");
    if (r != (7 as c_int)) {
        abort();
    }
    r = io.printf("%d\n", 0);
    r = io.printf("%d\n", 0);
    if (r != (2 as c_int)) {
        abort();
    }
    return 0;
}
