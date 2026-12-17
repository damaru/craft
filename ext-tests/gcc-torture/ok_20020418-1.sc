// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020418-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_expect drops to its condition and __builtin_trap
// c-note: becomes libc.abort(); the top/goto loop is written while true
// c-note: breaking when p.a < 62; pointer field accesses are unsafe.
use libc = cinclude("stdlib.h");
struct Foo { a: i32 }
fn gcc_crash(p: ptr Foo) -> void {
    unsafe {
        if ((*p).a < 52) {
            libc.abort();
        }
        while (true) {
            (*p).a += 1;
            if ((*p).a < 62) {
                break;
            }
        }
    }
}
fn main() -> i32 {
    var x: Foo = Foo { a: 0 };
    x.a = 53;
    gcc_crash((&x) as ptr Foo);
    libc.exit(0);
    return 0;
}
