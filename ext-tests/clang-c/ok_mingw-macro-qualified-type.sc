// source: refs/rust/src/llvm-project/clang/test/Sema/mingw-macro-qualified-type.c
// tags: sema msvc
// review: fixed added the missing main so the file links (it was aliases only)
// c-note: expected-no-diagnostics upstream (P41852: __stdcall must not be
// treated as a user macro in a qualified function-pointer type). SafeC has no
// calling-convention attributes and no macros, so WINAPI/CALLBACK are dropped:
// PSYMBOLSERVERCALLBACKPROC is a fn-pointer type alias taking (UINT_PTR,
// ULONG64, ULONG64, ULONG64). main is added (upstream has none).
type WINBOOL = i32;
type UINT_PTR = c_uint;
type PUINT_PTR = ptr c_uint;
type ULONG64 = c_ulonglong;
type PULONG64 = ptr c_ulonglong;

type PSYMBOLSERVERCALLBACKPROC = (UINT_PTR, ULONG64, ULONG64, ULONG64) -> WINBOOL;

fn main() -> i32 {
    return 0;
}
