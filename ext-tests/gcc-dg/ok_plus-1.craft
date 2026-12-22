// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/plus-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile (-std=iso9899:1990 -Wformat=2); tests printf
// c-note: format strings formed by string-literal + constant pointer
// c-note: arithmetic. #include "format.h" hand-resolved (nothing in
// c-note: it is used; printf is a hand extern). Each offset format
// c-note: is resolved by hand to the literal it denotes:
// c-note: "%%d\n"+1 is "%d\n" (one arg i), 5+"%.-*d%3d\n" is
// c-note: ".*d%3d\n" (the digraph-free suffix; the C call passes
// c-note: only i for two conversions, a dg-warning case kept
// c-note: form-for-form with the single argument).
// c-note: "%d%d"+2 is "" (two args kept), 3+"%d\n" is "\n" (no
// c-note: args kept). The last four lines ("%d\n"+i non-constant,
// c-note: +10 past the end, -1, +-1) are dg-warnings ("not a
// c-note: string"); they denote no usable format literal and are
// c-note: dropped. main added (compile-only C file, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const f1: str = "%d\n";
const f2: str = ".*d%3d\n";
const f3: str = "";
const f4: str = "\n";
fn foo(i: c_int) -> void {
    var r1: c_int = printf(raw_ptr(f1) as ptr const c_char, i);
    var r2: c_int = printf(raw_ptr(f2) as ptr const c_char, i);
    var r3: c_int = printf(raw_ptr(f3) as ptr const c_char, i, i);
    var r4: c_int = printf(raw_ptr(f4) as ptr const c_char);
    return;
}
fn main() -> i32 {
    return 0;
}
