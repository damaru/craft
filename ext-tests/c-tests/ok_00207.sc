// source: refs/c-testsuite/tests/single-exec/00207.c
// skip: C goto into a nested block is forbidden by SafeC spec (E403)
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: boom!
// run: boom!
// run: 11
// run: 12
// run: 0
// run: 1
// c-note: f1's VLA test[argc] becomes [2]c_char because f1 is only ever
// called with 2 and SafeC arrays need a compile-time length; the C names
// test and start are SafeC reserved words, renamed to t_arr and begin;
// the label sits inside the if(false) body as in C and the goto jumps into it;
// f2's three array sizes are the constants 1&&1, 1||1 and 1?1:1, all 1;
// f3's ternaries become if-expressions hoisted into typed vars, since a
// branch of a variadic call has no expected type to unify with
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn f1(var argc: i32) -> void {
    var t_arr: [2]c_char = [0, ..];
    if (false) {
lbl:
        var r1: c_int = printf("boom!\n");
    }
    var n: i32 = argc;
    argc -= 1;
    if (n == 0) {
        return;
    }
    goto lbl;
}
fn f2() -> void {
    goto begin;
    {
        var a: [1]i32 = [0, ..];
        var b: [1]i32 = [0, ..];
        var c: [1]i32 = [0, ..];
begin:
        a[0] = 0;
        b[0] = 0;
        c[0] = 0;
    }
}
fn f3() -> void {
    var t1: c_int = if (false) { printf("x1\n") } else { 11 };
    var r1: c_int = printf("%d\n", t1);
    var t2: c_int = if (true) { 12 } else { printf("x2\n") };
    var r2: c_int = printf("%d\n", t2);
    var t3: i32 = (false && (printf("x3\n") != 0)) as i32;
    var r3: c_int = printf("%d\n", t3);
    var t4: i32 = (true || (printf("x4\n") != 0)) as i32;
    var r4: c_int = printf("%d\n", t4);
}
fn main() -> i32 {
    f1(2);
    f2();
    f3();
    return 0;
}