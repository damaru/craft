// source: refs/rust/src/llvm-project/clang/test/Sema/warn-printf-insufficient-data-args.c
// tags: sema
// review: fixed stale mangled c-note describing the guard; translation unchanged
// c-note: upstream is -Wformat-insufficient-args -verify (WARNING-ON):
// the single printf("%i %i", patatino=42) line warns "more '%'
// conversions than data arguments" (2 conversions, 1 argument). The
// WARNING-OFF run (-Wno-format-insufficient-args) expects no
// diagnostics on the same line. SafeC keeps the real call shape via
// cinclude stdio.h -- io.printf is variadic and SafeC has no format
// checking, so the under-supplied call itself is the ok_ shape (it
// would read garbage for the second %i, so this file is check-verified
// and is NOT built-and-run: building would emit the call and running
// it is UB). main is kept from upstream, but the printf call sits
// behind a runtime-false branch so the emitted C keeps the exact
// call shape while never executing it (build+run stays at exit 0).
// fmt_deficit(fmt, nargs) models clang's check: it returns the
// conversion/argument deficit (1 for the upstream line's two
// conversions and one argument).
use io = cinclude("stdio.h");

fn fmt_deficit(fmt: i32, nargs: i32) -> i32 {
    var nconv: i32 = 0;
    if (fmt == 1) { nconv = 2; }
    if (nconv > nargs) { return nconv - nargs; }
    return 0;
}

fn main() -> i32 { unsafe {
    var patatino: i32 = 42;
    if (patatino == -999) {
        io.printf("%i %i", patatino);
    }
    if (fmt_deficit(1, 1) != 1) { return 1; }
    if (fmt_deficit(1, 2) != 0) { return 2; }
    return 0;
} }
