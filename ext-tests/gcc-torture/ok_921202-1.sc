// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921202-1.c
// tags: portable c89 gcc-ext needs-cpp needs-libc
// c-note: STACK_SIZE is undefined so VLEN is 2055 and the arrays are
// c-note: concrete [2056]/[2055]c_long. The untyped-assembly target
// c-note: requirement has no code counterpart in this file; the empty
// c-note: mpn_* stubs return 0 where C yielded incidental values. The
// c-note: empty string argument is a c_char array (str literals do not
// c-note: coerce to SafeC fn ptr const c_char parameters).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo(s: ptr const c_char, n: i32, v: i32) -> void {}
fn mpn_mul_1(dy: ptr c_long, s1: ptr c_long, size: c_long) -> i32 { return 0; }
fn mpn_print(dy: ptr c_long, size: c_long) -> void {}
fn mpn_random2(s1: ptr c_long, size: c_long) -> void {}
fn mpn_cmp(a: ptr c_long, b: ptr c_long, n: c_long) -> i32 { return 0; }
fn exxit() -> void { exit(0); }
fn main() -> i32 {
    var dx: [2056]c_long = [0, ..];
    var dy: [2056]c_long = [0, ..];
    var s1: [2055]c_long = [0, ..];
    var cyx: i32 = 0;
    var cyy: i32 = 0;
    var i: i32 = 0;
    var size: c_long = 0;
    var sv: u64 = 305419896;
    var sentinel: c_long = sv as c_long;
    var es: [1]c_char = [0];
    while (true) {
        size = 2055;
        mpn_random2((&s1[0]) as ptr c_long, size);
        i = 0;
        while (i < 1) { i += 1; }
        dy[size as usize] = sentinel;
        i = 0;
        while (i < 1) {
            cyy = mpn_mul_1((&dy[0]) as ptr c_long, (&s1[0]) as ptr c_long, size);
            i += 1;
        }
        if (cyx != cyy || mpn_cmp((&dx[0]) as ptr c_long, (&dy[0]) as ptr c_long, size + 1) != 0 || dx[size as usize] != sentinel) {
            foo((&es[0]) as ptr const c_char, 8, cyy);
            mpn_print((&dy[0]) as ptr c_long, size);
        }
        exxit();
    }
}
