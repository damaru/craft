// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58209.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __INTPTR_TYPE__ becomes isize and sizeof(T) becomes
// c-note: sizeof(isize) cast to isize. The recursive int<->ptr
// c-note: conversions and pointer arithmetic are in unsafe; the
// c-note: var global buffer is read there too. foo is defined
// c-note: before bar (no forward declarations).
extern "C" {
    fn abort() -> void;
}
var buf: [1024]isize = [0, ..];
fn foo(n: isize) -> ptr isize {
    unsafe {
        if (n == (0 as isize)) {
            return (&buf[0]) as ptr isize;
        }
        var s: isize = (foo(n - (1 as isize))) as isize;
        return ((s + (sizeof(isize) as isize)) as ptr isize);
    }
}
fn bar(n: isize) -> ptr isize {
    unsafe {
        if (n == (0 as isize)) {
            return (&buf[0]) as ptr isize;
        }
        return foo(n - (1 as isize)) + (1 as isize);
    }
}
fn main() -> i32 {
    unsafe {
        var ii: i32 = 0;
        while (ii < 27) {
            var iv: isize = ii as isize;
            var expv: ptr isize = ((&buf[0]) as ptr isize) + iv;
            if (foo(iv) != expv || bar(iv) != expv) {
                abort();
            }
            ii += 1;
        }
        return 0;
    }
}
