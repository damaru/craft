// source: refs/chibicc/test/compat.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: Qualifiers with no SafeC spelling (restrict, volatile, auto) are
// c-note: dropped. _Noreturn is kept in effect by the diverging exit call.
// c-note: The restrict static array parameter becomes a plain pointer.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn noreturn_fn(x: i32) -> void {
    libc.exit(0);
    return;
}
fn funcy_type(arg: ptr i32) -> void {
}
fn main() -> i32 {
    {
        var x1: i32 = 0;
    }
    {
        var x2: i32 = 0;
    }
    {
        var x3: i32 = 0;
    }
    {
        var x4: i32 = 0;
    }
    {
        var x5: ptr i32 = null;
    }
    {
        var x6: ptr ptr i32 = null;
    }
    var r: c_int = io.printf("OK\n");
    return 0;
}