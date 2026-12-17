// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031010-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: _Bool parameters become bool; long becomes c_long; the noinline
// c-note: attribute is dropped; a trailing return 0 follows abort() for the
// c-note: checker since abort is declared returning void here.
extern "C" {
    fn abort() -> void;
}
fn foo(ct: c_long, cf: c_long, p1: bool, p2: bool, p3: bool) -> c_long {
    var diff: c_long = ct - cf;
    var ct2: c_long = ct;
    var cf2: c_long = cf;
    if (p1) {
        if (p2) {
            if (p3) {
                var tmp: c_long = ct2;
                ct2 = cf2;
                cf2 = tmp;
            }
            diff = ct2 - cf2;
        }
        return diff;
    }
    abort();
    return 0 as c_long;
}
fn main() -> i32 {
    if (foo(2 as c_long, 3 as c_long, true, true, true) == (0 as c_long)) {
        abort();
    }
    return 0;
}
