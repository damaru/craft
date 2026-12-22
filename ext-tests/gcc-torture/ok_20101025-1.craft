// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20101025-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile dropped. noinline dropped. g_6 is initialized in main inside
// c-note: unsafe (item-level borrow of a global is E401); all global accesses
// c-note: are in unsafe via local copies.
var g_7: i32 = 0;
var g_6: ptr i32 = null;
var g_3: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(p_58: ptr i32) -> i32 {
    var pp: ptr i32 = p_58;
    unsafe {
        return *pp;
    }
}
fn f2(i: i32) -> void {
    unsafe {
        g_3 = i;
    }
    return;
}
fn f3() -> i32 {
    unsafe {
        var pp: ptr i32 = g_6;
        *pp = 1;
    }
    unsafe {
        f2(f1((&g_7) as ptr i32));
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        g_6 = (&g_7) as ptr i32;
    }
    f3();
    unsafe {
        if (g_3 != 1) {
            abort();
        }
    }
    exit(0);
    return 0;
}
