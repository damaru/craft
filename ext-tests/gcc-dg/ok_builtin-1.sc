// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/builtin-1.c
// tags: portable c99 needs-cpp needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -ffreestanding; the test checks
// c-note: that the __builtin_printf/__builtin_fprintf (and their _unlocked
// c-note: forms) keep their default format attributes, each %ld-with-int
// c-note: call carrying a dg-warning. SafeC has no __builtin_ spellings and
// c-note: no format checking, so the __builtin_ prefix is dropped by hand
// c-note: and the four calls become plain printf/fprintf (the _unlocked
// c-note: forms have no prelude spelling; declared here in extern "C" with
// c-note: the c99.sc parameter spellings). #include "format.h" is resolved
// c-note: by hand; stdout is a C macro with no SafeC spelling, so it is a
// c-note: global of the opaque foreign type FILE. The wrong-typed %ld calls
// c-note: are kept verbatim (the checker does not validate format strings).
extern "C" {
    type FILE;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn fprintf_unlocked(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn printf_unlocked(fmt: ptr const c_char, ...) -> c_int;
}
var stdout: ptr FILE;
fn foo(i: i32) -> void {
    var r1: c_int = fprintf(stdout, "%d", i);
    var r2: c_int = fprintf(stdout, "%ld", i);
    var r3: c_int = printf("%d", i);
    var r4: c_int = printf("%ld", i);
    var r5: c_int = fprintf_unlocked(stdout, "%d", i);
    var r6: c_int = fprintf_unlocked(stdout, "%ld", i);
    var r7: c_int = printf_unlocked("%d", i);
    var r8: c_int = printf_unlocked("%ld", i);
    return;
}
