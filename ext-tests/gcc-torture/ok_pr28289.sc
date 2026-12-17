// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr28289.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the ternary function-pointer call (mode != 0 ? ok :
// c-note: gen_x86_64_shrd)(0) is rewritten as if/else calls to the
// c-note: same targets. The unused-parameter attribute, the unused
// c-note: extern declarations (gen_x86_shrd_1) and volatile are
// c-note: dropped. The var global one is read in main inside unsafe.
// c-note: ok returns 0 after exit() for SafeC reachability.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn gen_x86_64_shrd(a: i32) -> i32 {
    return 0;
}
fn ok(i: i32) -> i32 {
    exit(i as c_int);
    return 0;
}
fn ix86_split_ashr(mode: i32) -> void {
    if (mode != 0) {
        ok(0);
    } else {
        gen_x86_64_shrd(0);
    }
}
var one: i32 = 1;
fn main() -> i32 {
    unsafe {
        ix86_split_ashr(one);
    }
    return 1;
}
