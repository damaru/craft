// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_branch-1.c
// tags: portable c99 needs-cpp needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; the MS twin of
// c-note: ok_branch-1.sc: checks printf format handling of
// c-note: conditional expressions (each mismatched branch pairs a
// c-note: %d/%ld format with the wrong-typed argument and carries
// c-note: a dg-warning). SafeC has no conditional-expression format
// c-note: checking and `e ? x : y` has no if-expression spelling for
// c-note: the format argument here, so every printf((c) ? F1 : F2, a)
// c-note: is split into if (c) { printf(F1, a); } else { printf(F2, a); }
// c-note: with both calls kept verbatim, including the wrong-typed
// c-note: pairings (the checker does not validate format strings).
// c-note: #include "format.h" is hand-resolved (printf in extern "C").
// c-note: Nested ternaries become nested if/else. C's printf(NULL,
// c-note: "foo") NULL format is a typed ptr const c_char var bound
// c-note: to null first (a bare null argument aborts the checker,
// c-note: E399), and the extra "foo" argument is a str var passed
// c-note: through raw_ptr; the dg-warnings have no SafeC counterpart.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(l: c_long, nfoo: i32) -> void {
    var s1: str = "%d foos";
    var s2: str = "%d foo";
    var s3: str = "%ld foos";
    var s4: str = "%ld foo";
    var s5: str = "1 foo";
    var s6: str = "many foos";
    var s7: str = "";
    var s8: str = "no foos";
    if (nfoo > 1) {
        var r1: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
    } else {
        var r2: c_int = printf(raw_ptr(s2) as ptr const c_char, nfoo);
    }
    if (l > 1) {
        var r3: c_int = printf(raw_ptr(s1) as ptr const c_char, l);
    } else {
        var r4: c_int = printf(raw_ptr(s2) as ptr const c_char, l);
    }
    if (l > 1) {
        var r5: c_int = printf(raw_ptr(s3) as ptr const c_char, l);
    } else {
        var r6: c_int = printf(raw_ptr(s2) as ptr const c_char, l);
    }
    if (l > 1) {
        var r7: c_int = printf(raw_ptr(s1) as ptr const c_char, l);
    } else {
        var r8: c_int = printf(raw_ptr(s4) as ptr const c_char, l);
    }
    if (nfoo > 1) {
        var r9: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
    } else {
        var r10: c_int = printf(raw_ptr(s5) as ptr const c_char, nfoo);
    }
    if (nfoo > 1) {
        var r11: c_int = printf(raw_ptr(s6) as ptr const c_char, nfoo);
    } else {
        var r12: c_int = printf(raw_ptr(s5) as ptr const c_char, nfoo);
    }
    if (nfoo > 1) {
        var r13: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
    } else {
        var r14: c_int = printf(raw_ptr(s7) as ptr const c_char, nfoo);
    }
    if (nfoo > 1) {
        var r15: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
    } else {
        if (nfoo > 0) {
            var r16: c_int = printf(raw_ptr(s5) as ptr const c_char, nfoo);
        } else {
            var r17: c_int = printf(raw_ptr(s8) as ptr const c_char, nfoo);
        }
    }
    if (nfoo > 1) {
        var r18: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
    } else {
        if (nfoo > 0) {
            var r19: c_int = printf(raw_ptr(s2) as ptr const c_char, nfoo);
        } else {
            var r20: c_int = printf(raw_ptr(s3) as ptr const c_char, nfoo);
        }
    }
    if (nfoo > 1) {
        var r21: c_int = printf(raw_ptr(s3) as ptr const c_char, nfoo);
    } else {
        if (nfoo > 0) {
            var r22: c_int = printf(raw_ptr(s2) as ptr const c_char, nfoo);
        } else {
            var r23: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
        }
    }
    if (nfoo > 1) {
        var r24: c_int = printf(raw_ptr(s3) as ptr const c_char, nfoo);
    } else {
        if (nfoo > 0) {
            var r25: c_int = printf(raw_ptr(s2) as ptr const c_char, nfoo);
        } else {
            var r26: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
        }
    }
    var fmtnull: ptr const c_char = null;
    var foo_arg: str = "foo";
    var r27: c_int = printf(fmtnull, raw_ptr(foo_arg) as ptr const c_char);
    return;
}
fn main() -> i32 {
    return 0;
}
