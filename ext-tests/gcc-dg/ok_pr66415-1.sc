// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr66415-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -Wformat; fn1 calls __builtin_printf with a
// c-note: format containing %d but no matching argument -- a -Wformat
// c-note: warning (column 71), and the dg multiline output is just
// c-note: the caret diagnostic rendering, with no SafeC counterpart.
// c-note: SafeC does not validate format strings against variadic
// c-note: arguments, so the call type-checks as written (declared
// c-note: directly as printf from stdio). The 71-x format literal is
// c-note: bound in a named const so raw_ptr(s) as ptr const c_char
// c-note: has a place (E306 applies to literals; the plain literal
// c-note: argument spelling is used, as in ok_asm_fprintf-1.sc).
// c-note: No main in C, none added.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const fmt71: str = "xxxxxxxxxxxxxxxxx%dxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";
fn fn1() -> void {
    printf(raw_ptr(fmt71) as ptr const c_char);
    return;
}
