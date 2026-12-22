// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bcp-1.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: __builtin_constant_p is rewritten with its known results: the
// c-note: bad* functions (non-constant arguments, including the
// c-note: unevaluated global++ in bad1) return 0, the good* functions
// c-note: return 1, and opt0/opt1/opt2 return the inlined-constant
// c-note: result 1; the N(arr) sizeof macro becomes literal table
// c-note: lengths; table elements are read inside unsafe (E401 for var
// c-note: globals; const fn-pointer tables fail E511),
// c-note: volatile, externally_visible and the gnu89-inline
// c-note: option are dropped; the #ifdef __OPTIMIZE__ opt loop is kept.
var g_val: i32 = 0;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn bad0() -> i32 {
    return 0;
}
fn bad1() -> i32 {
    return 0;
}
fn bad2(x: i32) -> i32 {
    return 0;
}
fn bad3(x: i32) -> i32 {
    return 0;
}
fn bad4(x: ptr const c_char) -> i32 {
    return 0;
}
fn bad5() -> i32 {
    return bad2(1);
}
fn bad6(x: i32) -> i32 {
    return 0;
}
fn bad7() -> i32 {
    return 0;
}
fn bad8() -> i32 {
    return 0;
}
fn bad9(x: ptr const c_char) -> i32 {
    return 0;
}
fn bad10() -> i32 {
    return 0;
}
fn good0() -> i32 {
    return 1;
}
fn good1() -> i32 {
    return 1;
}
fn good2() -> i32 {
    return 1;
}
fn opt0() -> i32 {
    return 1;
}
fn opt1() -> i32 {
    return 1;
}
fn opt2() -> i32 {
    return 1;
}
var bad_t0: [6]() -> i32 = [bad0, bad1, bad5, bad7, bad8, bad10];
var bad_t1: [3](i32) -> i32 = [bad2, bad3, bad6];
var bad_t2: [2](ptr const c_char) -> i32 = [bad4, bad9];
var good_t0: [3]() -> i32 = [good0, good1, good2];
var opt_t0: [3]() -> i32 = [opt0, opt1, opt2];
fn main() -> i32 {
    var hiarr: [3]c_char = ['h' as c_char, 'i' as c_char, 0];
    for (var i: i32 = 0; i < 6; i += 1) {
        var f0: () -> i32 = bad0;
        unsafe {
            f0 = bad_t0[i];
        }
        if (f0() != 0) {
            abort();
        }
    }
    for (var i1: i32 = 0; i1 < 3; i1 += 1) {
        var f1: (i32) -> i32 = bad2;
        unsafe {
            f1 = bad_t1[i1];
        }
        if (f1(1) != 0) {
            abort();
        }
    }
    for (var i2: i32 = 0; i2 < 2; i2 += 1) {
        var f2: (ptr const c_char) -> i32 = bad4;
        unsafe {
            f2 = bad_t2[i2];
        }
        if (f2((&hiarr[0]) as ptr const c_char) != 0) {
            abort();
        }
    }
    for (var i3: i32 = 0; i3 < 3; i3 += 1) {
        var f3: () -> i32 = good0;
        unsafe {
            f3 = good_t0[i3];
        }
        if (f3() == 0) {
            abort();
        }
    }
    for (var i4: i32 = 0; i4 < 3; i4 += 1) {
        var f4: () -> i32 = opt0;
        unsafe {
            f4 = opt_t0[i4];
        }
        if (f4() == 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
