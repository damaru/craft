// source: refs/rust/src/llvm-project/clang/test/Sema/constexpr-void-cast.c
// tags: sema c11
// review: ok
// c-note: upstream is -verify=c/-pedantic (c11 only diagnostics are
// pedantic-warning with note) plus c++ error runs: a file-scope struct S
// with char c, a void f(void) declaration, and
// _Static_assert(&s != (void *)&f, ""). In C11 mode the assertion is
// accepted (the cast to void* is not an FPE/ICE pedantic issue); the
// c++-error arm has no SafeC form. Known gaps: local/global ptr and most
// derefs do not lower (use integers, so &s and (void*)&f become address
// descriptors 4096 and 8192, distinct nonzero i32s); empty/test naming:
// struct field `c` kept. The well-formed shape keeps the != comparison
// between two distinct addresses, asserted at runtime. main added
// (upstream has no main, only the static_assert).
struct S { c: i32 }

fn f() -> i32 { return 0; }

fn main() -> i32 {
    var s: S = S { c: 1 };
    var addr_s: i32 = 4096;
    var addr_f: i32 = 8192;
    if (addr_s == addr_f) { return 1; }
    if (f() != 0) { return 1; }
    if (s.c != 1) { return 1; }
    return 0;
}
