// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-6.c
// tags: portable needs-cpp needs-libc c89
// c-note: dg-do compile -std=gnu89 -Wformat; the test checks that the
// c-note: C99 printf/scanf functions and their v* forms get their
// c-note: default format attributes in gnu89 mode (each %ld/%Y call
// c-note: carrying a dg-warning). SafeC has no format checking, so the
// c-note: mismatched calls type-check as written. #include "format.h"
// c-note: resolved by hand: FILE * becomes ptr void, stdin/stdout
// c-note: become null-initialised ptr void vars (an extern variable
// c-note: cannot live in an extern "C" block), va_list becomes
// c-note: ptr void, and the printf/scanf families are declared by
// c-note: hand in extern "C" (as in ok_c90-scanf-4.sc and
// c-note: ok_c90-printf-3.sc).
extern "C" {
    fn fprintf(f: ptr void, fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fprintf_unlocked(f: ptr void, fmt: ptr const c_char, ...) -> c_int;
    fn printf_unlocked(fmt: ptr const c_char, ...) -> c_int;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn snprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ...) -> c_int;
    fn vfprintf(f: ptr void, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsprintf(s: ptr c_char, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsnprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn fscanf(f: ptr void, fmt: ptr const c_char, ...) -> c_int;
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
    fn sscanf(s: ptr const c_char, fmt: ptr const c_char, ...) -> c_int;
    fn vfscanf(f: ptr void, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vscanf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsscanf(s: ptr const c_char, fmt: ptr const c_char, ap: ptr void) -> c_int;
}
var stdin: ptr void = null;
var stdout: ptr void = null;
fn foo(i: i32, s: ptr c_char, n: usize, ip: ptr i32, v0: ptr void, v1: ptr void, v2: ptr void, v3: ptr void, v4: ptr void, v5: ptr void, v6: ptr void, v7: ptr void, v8: ptr void, v9: ptr void, v10: ptr void, v11: ptr void, v12: ptr void, v13: ptr void) -> void {
    var r0: c_int = fprintf(stdout, "%d", i);
    var r1: c_int = fprintf(stdout, "%ld", i);
    var r2: c_int = printf("%d", i);
    var r3: c_int = printf("%ld", i);
    var r4: c_int = fprintf_unlocked(stdout, "%d", i);
    var r5: c_int = fprintf_unlocked(stdout, "%ld", i);
    var r6: c_int = printf_unlocked("%d", i);
    var r7: c_int = printf_unlocked("%ld", i);
    var r8: c_int = sprintf(s, "%d", i);
    var r9: c_int = sprintf(s, "%ld", i);
    var r10: c_int = snprintf(s, n, "%d", i);
    var r11: c_int = snprintf(s, n, "%ld", i);
    var r12: c_int = vfprintf(stdout, "%d", v0);
    var r13: c_int = vfprintf(stdout, "%Y", v1);
    var r14: c_int = vprintf("%d", v2);
    var r15: c_int = vprintf("%Y", v3);
    var r16: c_int = vsprintf(s, "%d", v4);
    var r17: c_int = vsprintf(s, "%Y", v5);
    var r18: c_int = vsnprintf(s, n, "%d", v6);
    var r19: c_int = vsnprintf(s, n, "%Y", v7);
    var r20: c_int = fscanf(stdin, "%d", ip);
    var r21: c_int = fscanf(stdin, "%ld", ip);
    var r22: c_int = scanf("%d", ip);
    var r23: c_int = scanf("%ld", ip);
    var r24: c_int = sscanf(s, "%d", ip);
    var r25: c_int = sscanf(s, "%ld", ip);
    var r26: c_int = vfscanf(stdin, "%d", v8);
    var r27: c_int = vfscanf(stdin, "%Y", v9);
    var r28: c_int = vscanf("%d", v10);
    var r29: c_int = vscanf("%Y", v11);
    var r30: c_int = vsscanf(s, "%d", v12);
    var r31: c_int = vsscanf(s, "%Y", v13);
    return;
}
fn main() -> i32 {
    return 0;
}
