// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36343.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attributes are dropped. The type-punning
// c-note: casts between ptr ptr i32 and ptr f32 are inside unsafe,
// c-note: with the q pointer copied from the parameter first.
extern "C" {
    fn abort() -> void;
}
fn bar(p: ptr ptr i32) -> void {
    var q: ptr f32 = null;
    unsafe {
        q = p as ptr f32;
        *q = 0.0;
    }
}
fn foo(b: i32) -> f32 {
    var i: i32 = 0;
    var f: f32 = 1.0;
    var p: ptr ptr i32 = null;
    if (b != 0) {
        unsafe {
            p = (&i) as ptr ptr i32;
        }
    } else {
        var fp: ptr f32 = (&f) as ptr f32;
        unsafe {
            p = fp as ptr ptr i32;
        }
    }
    bar(p);
    if (b != 0) {
        var v: i32 = 0;
        unsafe {
            v = **p;
        }
        return v as f32;
    }
    return f;
}
fn main() -> i32 {
    if (foo(0) != 0.0) {
        abort();
    }
    return 0;
}
