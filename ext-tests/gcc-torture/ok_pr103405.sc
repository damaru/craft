// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr103405.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the nested check fn is lifted to a top-level fn taking
// c-note: the captured i/j pointers as parameters (SafeC has no
// c-note: nested functions); _Bool spells bool; static inline is
// c-note: dropped; malloc is extern "C" and its result is cast
// c-note: in unsafe; sizeof(int) is the concrete 4.
extern "C" {
    fn abort() -> void;
    fn malloc(n: usize) -> ptr void;
}
fn starter(a: i32) -> ptr i32 {
    var b: ptr i32 = null;
    unsafe {
        b = malloc(4 as usize) as ptr i32;
        *b = a;
    }
    return b;
}
fn equal_fn(l: ptr i32, r: ptr i32) -> bool {
    if (l == null) {
        abort();
    }
    if (r == null) {
        abort();
    }
    var lv: i32 = 0;
    var rv: i32 = 0;
    unsafe {
        lv = *l;
        rv = *r;
    }
    return rv == lv;
}
fn check_fn(a: bool, ip: ptr i32, jp: ptr i32) -> void {
    var t: bool = equal_fn(ip, jp);
    if (a && t) {
        abort();
    }
    var t1: bool = equal_fn(ip, jp);
    if (!a && !t1) {
        abort();
    }
}
fn main() -> i32 {
    var i: ptr i32 = starter(1);
    var j: ptr i32 = starter(0);
    check_fn(true, i, j);
    i = starter(0);
    check_fn(false, i, j);
    return 0;
}
