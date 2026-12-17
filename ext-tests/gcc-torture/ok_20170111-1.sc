// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20170111-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noclone,noinline)) dropped; s->e and
// c-note: s->f[a]-- are (*s).e / (*s).f accesses in unsafe, the pointer
// c-note: index step is explicit through a local pointer pp.
extern "C" {
    fn abort() -> void;
}
struct S { a: c_short, b: c_longlong, c1: c_short, d: c_char, e: c_ushort, f: ptr c_long }
fn foo(s: ptr S) -> c_long {
    unsafe {
        var av: c_long = 1 / ((*s).e as c_long);
        var pp: ptr c_long = (*s).f;
        if (av != 0) {
            pp = pp + (av as i32);
        }
        *pp = *pp - 1;
        return av;
    }
}
fn main() -> i32 {
    var val: c_long = 1;
    var s: S = S { a: 0, b: 0, c1: 0, d: 0, e: 2, f: (&val) as ptr c_long };
    val = foo((&s) as ptr S);
    if (val != 0) {
        abort();
    }
    return 0;
}
