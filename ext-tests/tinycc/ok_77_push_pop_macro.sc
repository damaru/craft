// source: refs/tinycc/tests/tests2/77_push_pop_macro.c
// tags: portable c89 needs-libc needs-cpp
// run: abort = 111
// run: abort = 222
// run: abort = 333
// run: abort = 222
// run: abort = 111
// c-note: #pragma push_macro/pop_macro resolved by hand: abort is
// c-note: 111, then 222, then 333, then pops restore 222 and 111.
use io = cinclude("stdio.h");

fn main() -> i32 {
    var abort_s: str = "111";
    io.printf("abort = %s\n", abort_s);
    abort_s = "222";
    io.printf("abort = %s\n", abort_s);
    abort_s = "333";
    io.printf("abort = %s\n", abort_s);
    abort_s = "222";
    io.printf("abort = %s\n", abort_s);
    abort_s = "111";
    io.printf("abort = %s\n", abort_s);
    return 0;
}
