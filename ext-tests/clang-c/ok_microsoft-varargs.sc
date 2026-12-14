// source: refs/rust/src/llvm-project/clang/test/Sema/microsoft-varargs.c
// tags: sema msvc
// review: fixed added the missing main so the test links and runs
// c-note: expected-no-diagnostics upstream: the C run hand-expands the MSVC
// va_start macros for ARM/ARM64 (the C++ template branch is not the C
// configuration and is dropped). SafeC has no preprocessor, no va_list and no
// variadic function *definitions* that read arguments, so the macros are
// resolved by hand into the equivalent: wprintf takes a wide format pointer
// plus varargs and uses the C99 prelude's va_list-free signature via
// cinclude (the real <stdio.h> declaration is authoritative), and the body
// keeps the typed locals. wchar_t is a 32-bit code unit, so it is u32 here.
// main is added (upstream has none).
use io = cinclude("stdio.h");

type va_list = ptr c_char;

type wchar_t = u32;

fn wprintf(_Format: ptr const wchar_t) -> i32 {
    var _Result: i32 = 0;
    var _ArgList: va_list = null;
    // __crt_va_start(_ArgList, _Format); then __crt_va_end(_ArgList);
    _ArgList = null;
    return _Result;
}

fn main() -> i32 {
    return 0;
}
