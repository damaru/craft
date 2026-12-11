// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_plus-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat=2; the
// c-note: warnings for literal+offset formats have no SafeC
// c-note: counterpart (no format checking), so the calls are kept.
// c-note: Each literal is bound in a named const; literal+K is pointer
// c-note: arithmetic on raw_ptr(lit) written bare (unsafe blocks are
// c-note: E399, per TRANSLATION.md Pointers). C's K + literal commutes
// c-note: to raw_ptr(lit) + K, and "%d\n" + -1 is raw_ptr(lit) - 1.
// c-note: raw_ptr(str) is ptr(u8), so each result takes an explicit
// c-note: `as ptr const c_char` to match printf's parameter (E300).
use io = cinclude("stdio.h");

const L1: str = "%%d\n";
const L2: str = "%.-*d%3d\n";
const L3: str = "%d%d";
const L4: str = "%d\n";

fn foo(i: i32) -> void {
    io.printf((raw_ptr(L1) + 1) as ptr const c_char, i);
    io.printf((raw_ptr(L2) + 5) as ptr const c_char, i);
    io.printf((raw_ptr(L3) + 2) as ptr const c_char, i, i);
    io.printf((raw_ptr(L4) + 3) as ptr const c_char);
    io.printf((raw_ptr(L4) + (i as usize)) as ptr const c_char, i);
    io.printf((raw_ptr(L4) + 10) as ptr const c_char);
    io.printf((raw_ptr(L4) - 1) as ptr const c_char, i);
    io.printf((raw_ptr(L4) + (-1)) as ptr const c_char, i);
}
