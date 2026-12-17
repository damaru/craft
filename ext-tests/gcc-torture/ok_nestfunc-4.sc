// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-4.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: DEPTH is resolved to 500 (no STACK_SIZE define). The
// c-note: mutually recursive foo/bar are merged into one
// c-note: self-recursive fn both(stage) (stage 0 is foo, stage 1
// c-note: is bar) because SafeC has no forward declarations; the
// c-note: level global becomes level_g, accessed in unsafe.
var level_g: c_long = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn both(stage: i32) -> c_long {
    if (stage == 0) {
        var tmp: c_long = 0 as c_long;
        unsafe {
            level_g = level_g + 1;
            tmp = level_g;
        }
        return both(1) + tmp;
    }
    var tmp2: c_long = 0 as c_long;
    unsafe {
        tmp2 = level_g;
    }
    if (tmp2 > (500 as c_long) - 1) {
        return (0 as c_long) - 42 - tmp2;
    }
    return both(0) - tmp2;
}
fn main() -> i32 {
    if (both(0) == (0 as c_long) - 42) {
        exit(0);
    }
    abort();
    return 0;
}
