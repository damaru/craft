// source: refs/rust/src/llvm-project/clang/test/Sema/ms-wchar.c
// tags: sema ms-extensions
// review: ok
// c-note: upstream -verify (i386-pc-win32, -fms-extensions): wchar_t is
// an unknown type name (expected-error), __wchar_t is the MS-extension
// distinct wide-char type with __wchar_t g = L'a', a second `unsigned
// short g` is a redefinition error (different type from __wchar_t), and
// __wchar_t s[] = L"Hello world!" / __wchar_t t[] = 1 are array-initializer
// errors. SafeC has no wchar_t/__wchar_t wide literals, so: the wchar_t f
// declaration becomes a well-formed c_ushort-returning fn f, __wchar_t
// becomes c_ushort (x as c_char emits an undefined helper, and explicit
// c_ushort keeps the width), L'a' becomes the plain integer 97 in a named
// c_ushort local (literal casts like 0 as c_uint are E314, hence the
// typed local), the redefinition pair becomes two distinctly named locals
// gv (the __wchar_t one) and gs (the unsigned short one), and the two bad
// array initialisers become well-formed [2]c_ushort arrays (s keeps two
// lanes modelling the wide string, t keeps [1]). main added for run mode
// (the C test has none), returns 0 only if gv holds 97 and gs is 0.
fn f() -> c_ushort {
    return 0;
}

fn main() -> i32 {
    var gv: c_ushort = 97;
    var gs: c_ushort = 0;
    var s: [2]c_ushort = [72, 101];
    var t: [1]c_ushort = [1];
    var r: c_ushort = f();
    if (r != 0) { return 1; }
    if (gv != 97) { return 2; }
    if (gs != 0) { return 3; }
    if (s[0] != 72) { return 4; }
    return 0;
}
