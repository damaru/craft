// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/branch-1.c
// tags: portable c99 needs-cpp needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; the test checks printf format
// c-note: handling of conditional expressions (each mismatched branch pairs
// c-note: a %d/%ld format with the wrong-typed argument and carries a
// c-note: dg-warning). SafeC has no conditional-expression format checking
// c-note: and `e ? x : y` has no if-expression spelling for the format
// c-note: argument here, so every printf((c) ? F1 : F2, a) is split into
// c-note: if (c) { printf(F1, a); } else { printf(F2, a); } with both calls
// c-note: kept verbatim, including the wrong-typed pairings (the checker
// c-note: does not validate format strings against the variadic arguments).
// c-note: #include "format.h" is resolved by hand (printf in extern "C").
// c-note: Nested ternaries become nested if/else. C's printf(0, "foo") NULL
// c-note: format is a typed ptr const c_char var bound to null first (a bare
// c-note: null argument aborts the checker), and the extra "foo" argument
// c-note: is kept as a str var passed through raw_ptr; the dg-warnings
// c-note: ("too many", "null") have no SafeC counterpart.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(l: c_long, nfoo: i32) -> void {
    var s1: str = "%d foos";
    var s2: str = "%d foo";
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
    var s3: str = "%ld foos";
    if (l > 1) {
        var r5: c_int = printf(raw_ptr(s3) as ptr const c_char, l);
    } else {
        var r6: c_int = printf(raw_ptr(s2) as ptr const c_char, l);
    }
    var s4: str = "%ld foo";
    if (l > 1) {
        var r7: c_int = printf(raw_ptr(s1) as ptr const c_char, l);
    } else {
        var r8: c_int = printf(raw_ptr(s4) as ptr const c_char, l);
    }
    var s5: str = "1 foo";
    if (nfoo > 1) {
        var r9: c_int = printf(raw_ptr(s1) as ptr const c_char, nfoo);
    } else {
        var r10: c_int = printf(raw_ptr(s5) as ptr const c_char, nfoo);
    }
    var s6: str = "many foos";
    if (nfoo > 1) {
        var r11: c_int = printf(raw_ptr(s6) as ptr const c_char, nfoo);
    } else {
        var r12: c_int = printf(raw_ptr(s5) as ptr const c_char, nfoo);
    }
    var s7: str = "";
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
            var s8: str = "no foos";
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
