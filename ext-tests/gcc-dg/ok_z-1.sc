// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/z-1.c
// tags: portable needs-libc
// c-note: dg-do compile -Wformat; dg-bogus probes dropped. SafeC has
// c-note: no format checking and no preprocessor, so #include
// c-note: "format.h" is resolved by hand: printf is a cinclude builtin
// c-note: via io, scanf is not in the c99 stdio prelude so it is a hand
// c-note: extern, and size_t is usize as in the C99 table. The pointee
// c-note: of the %zu scanf is a bare & deref (&t as ptr usize), which
// c-note: the checker accepts without an unsafe block (TRANSLATION.md,
// c-note: Pointers). The checker does not validate format strings
// c-note: against variadic arguments, so the %Zu form type-checks too.
use io = cinclude("stdio.h");
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo() -> usize {
    var t: usize = 0;
    scanf("%zu", (&t) as ptr usize);
    return t;
}
fn bar(t: usize) -> void {
    io.printf("%zu\n", t);
}
fn baz(t: usize) -> void {
    io.printf("%Zu\n", t);
}
