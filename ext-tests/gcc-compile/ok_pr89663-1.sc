// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89663-1.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the dg gnu17/non_strict_prototype lines are dropped.
// c-note: The K&R-style empty parameter lists are normalised to
// c-note: the argument type used at the call sites (i32); the
// c-note: function-like macro T is expanded by hand and the
// c-note: p[n++] sequencing is made explicit. The float/long
// c-note: double variants are declared with the return types
// c-note: named in the C file. Results convert to c_longlong.
extern "C" {
    fn irint(x: i32) -> i32;
    fn lrint(x: i32) -> c_long;
    fn llrint(x: i32) -> c_longlong;
    fn iround(x: i32) -> i32;
    fn lround(x: i32) -> c_long;
    fn llround(x: i32) -> c_longlong;
    fn iceil(x: i32) -> i32;
    fn lceil(x: i32) -> c_long;
    fn llceil(x: i32) -> c_longlong;
    fn ifloor(x: i32) -> i32;
    fn lfloor(x: i32) -> c_long;
    fn llfloor(x: i32) -> c_longlong;
    fn irintf(x: i32) -> i32;
    fn lrintf(x: i32) -> c_long;
    fn llrintf(x: i32) -> c_longlong;
    fn iroundf(x: i32) -> i32;
    fn lroundf(x: i32) -> c_long;
    fn llroundf(x: i32) -> c_longlong;
    fn iceilf(x: i32) -> i32;
    fn lceilf(x: i32) -> c_long;
    fn llceilf(x: i32) -> c_longlong;
    fn ifloorf(x: i32) -> i32;
    fn lfloorf(x: i32) -> c_long;
    fn llfloorf(x: i32) -> c_longlong;
    fn irintl(x: i32) -> i32;
    fn lrintl(x: i32) -> c_long;
    fn llrintl(x: i32) -> c_longlong;
    fn iroundl(x: i32) -> i32;
    fn lroundl(x: i32) -> c_long;
    fn llroundl(x: i32) -> c_longlong;
    fn iceill(x: i32) -> i32;
    fn lceill(x: i32) -> c_long;
    fn llceill(x: i32) -> c_longlong;
    fn ifloorl(x: i32) -> i32;
    fn lfloorl(x: i32) -> c_long;
    fn llfloorl(x: i32) -> c_longlong;
}
fn foo(p: ptr c_longlong) -> void {
    var n: i32 = 0;
    unsafe {
        p[n] = irint(1) as c_longlong;
        n += 1;
        p[n] = lrint(1) as c_longlong;
        n += 1;
        p[n] = llrint(1) as c_longlong;
        n += 1;
        p[n] = iround(1) as c_longlong;
        n += 1;
        p[n] = lround(1) as c_longlong;
        n += 1;
        p[n] = llround(1) as c_longlong;
        n += 1;
        p[n] = iceil(1) as c_longlong;
        n += 1;
        p[n] = lceil(1) as c_longlong;
        n += 1;
        p[n] = llceil(1) as c_longlong;
        n += 1;
        p[n] = ifloor(1) as c_longlong;
        n += 1;
        p[n] = lfloor(1) as c_longlong;
        n += 1;
        p[n] = llfloor(1) as c_longlong;
        n += 1;
        p[n] = irintf(1) as c_longlong;
        n += 1;
        p[n] = lrintf(1) as c_longlong;
        n += 1;
        p[n] = llrintf(1) as c_longlong;
        n += 1;
        p[n] = iroundf(1) as c_longlong;
        n += 1;
        p[n] = lroundf(1) as c_longlong;
        n += 1;
        p[n] = llroundf(1) as c_longlong;
        n += 1;
        p[n] = iceilf(1) as c_longlong;
        n += 1;
        p[n] = lceilf(1) as c_longlong;
        n += 1;
        p[n] = llceilf(1) as c_longlong;
        n += 1;
        p[n] = ifloorf(1) as c_longlong;
        n += 1;
        p[n] = lfloorf(1) as c_longlong;
        n += 1;
        p[n] = llfloorf(1) as c_longlong;
        n += 1;
        p[n] = irintl(1) as c_longlong;
        n += 1;
        p[n] = lrintl(1) as c_longlong;
        n += 1;
        p[n] = llrintl(1) as c_longlong;
        n += 1;
        p[n] = iroundl(1) as c_longlong;
        n += 1;
        p[n] = lroundl(1) as c_longlong;
        n += 1;
        p[n] = llroundl(1) as c_longlong;
        n += 1;
        p[n] = iceill(1) as c_longlong;
        n += 1;
        p[n] = lceill(1) as c_longlong;
        n += 1;
        p[n] = llceill(1) as c_longlong;
        n += 1;
        p[n] = ifloorl(1) as c_longlong;
        n += 1;
        p[n] = lfloorl(1) as c_longlong;
        n += 1;
        p[n] = llfloorl(1) as c_longlong;
        n += 1;
    }
}
