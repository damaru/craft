// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64756.c
// tags: portable c99 needs-libc gcc-ext
// c-note: globals a/tmp/c/e/f are renamed ga/gtmp/gc_ptr/ge_ptr/gf
// c-note: (c and e keep the g prefix to avoid the local g); volatile
// c-note: is dropped and the no-op d || d expression is dropped;
// c-note: file-scope pointers c/e = &tmp are built inside fn1's
// c-note: unsafe block; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gtmp: ptr i32 = null;
var gc_ptr: ptr ptr i32 = null;
var ge_ptr: ptr ptr i32 = null;
var gf: c_uint = 0;
var gd: i32 = 0;
fn fn1(p: ptr i32) -> void {
    unsafe {
        gc_ptr = (&gtmp) as ptr ptr i32;
        ge_ptr = (&gtmp) as ptr ptr i32;
        while ((gf < (1 as c_uint))) {
            var gg: i32 = 1;
            while (gg >= 0) {
                var cp: ptr ptr i32 = gc_ptr;
                *cp = p;
                if (gtmp != ((&ga) as ptr i32)) {
                    abort();
                }
                var ep: ptr ptr i32 = ge_ptr;
                *ep = null;
                gg -= 1;
            }
            gf += (1 as c_uint);
        }
    }
}
fn main() -> i32 {
    unsafe {
        var ap: ptr i32 = (&ga) as ptr i32;
        fn1(ap);
    }
    return 0;
}
