// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93249.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strncpy is rewritten by the strncpy2 helper
// c-note: implementing strncpy semantics (copy until NUL or n,
// c-note: then pad the rest with zeros) through local pointer
// c-note: copies inside unsafe; string literals become c_char
// c-note: arrays; destination/source pointers into the var globals
// c-note: a/b/c are built inside unsafe; checks read copies.
extern "C" {
    fn abort() -> void;
}
var a: [2]c_char = [0, ..];
var b: [4]c_char = [0, ..];
var c: [6]c_char = [0, ..];
fn strncpy2(dst: ptr c_char, src: ptr const c_char, n: usize) -> void {
    var dp: ptr c_char = dst;
    var sp: ptr const c_char = src;
    var i: usize = 0;
    while (i < n) {
        var ch: c_char = 0;
        unsafe {
            ch = sp[i];
            dp[i] = ch;
        }
        i += 1;
        if (ch == (0 as c_char)) {
            while (i < n) {
                unsafe {
                    dp[i] = 0;
                }
                i += 1;
            }
        }
    }
}
fn foo() -> void {
    var darr: [2]c_char = [0, 17 as c_char];
    var dp1: ptr c_char = null;
    var sp1: ptr const c_char = null;
    var dp2: ptr c_char = null;
    var sp2: ptr const c_char = null;
    unsafe {
        dp1 = (&b[2]) as ptr c_char;
        sp1 = (&darr[0]) as ptr const c_char;
        dp2 = (&b[1]) as ptr c_char;
        sp2 = (&a[0]) as ptr const c_char;
    }
    strncpy2(dp1, sp1, 2 as usize);
    strncpy2(dp2, sp2, 2 as usize);
    var bb: [4]c_char = [0, ..];
    unsafe {
        bb = b;
    }
    if (bb[0] != (0 as c_char) || bb[1] != (0 as c_char) || bb[2] != (0 as c_char) || bb[3] != (0 as c_char)) {
        abort();
    }
}
fn bar() -> void {
    var sarr: [3]c_char = [0, 17 as c_char, 0];
    var dp1: ptr c_char = null;
    var sp1: ptr const c_char = null;
    var dp2: ptr c_char = null;
    var sp2: ptr const c_char = null;
    unsafe {
        dp1 = (&b[2]) as ptr c_char;
        sp1 = (&sarr[0]) as ptr const c_char;
        dp2 = (&b[1]) as ptr c_char;
        sp2 = (&a[0]) as ptr const c_char;
    }
    strncpy2(dp1, sp1, 2 as usize);
    strncpy2(dp2, sp2, 2 as usize);
    var bb: [4]c_char = [0, ..];
    unsafe {
        bb = b;
    }
    if (bb[0] != (0 as c_char) || bb[1] != (0 as c_char) || bb[2] != (0 as c_char) || bb[3] != (0 as c_char)) {
        abort();
    }
}
fn baz() -> void {
    var sarr: [5]c_char = [17 as c_char, 17 as c_char, 0, 17 as c_char, 0];
    var dp1: ptr c_char = null;
    var sp1: ptr const c_char = null;
    var dp2: ptr c_char = null;
    var sp2: ptr const c_char = null;
    unsafe {
        dp1 = (&c[2]) as ptr c_char;
        sp1 = (&sarr[0]) as ptr const c_char;
        dp2 = (&c[1]) as ptr c_char;
        sp2 = (&a[0]) as ptr const c_char;
    }
    strncpy2(dp1, sp1, 4 as usize);
    strncpy2(dp2, sp2, 2 as usize);
    var cc: [6]c_char = [0, ..];
    unsafe {
        cc = c;
    }
    if (cc[0] != (0 as c_char) || cc[1] != (0 as c_char) || cc[2] != (0 as c_char) || cc[3] != (17 as c_char) || cc[4] != (0 as c_char) || cc[5] != (0 as c_char)) {
        abort();
    }
}
fn main() -> i32 {
    foo();
    bar();
    baz();
    return 0;
}
