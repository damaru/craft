// source: refs/rust/src/llvm-project/clang/test/Sema/align-x86-abi7.c
// tags: sema c11
// review: fixed E401 migration: 3 read-only globals `g_longlong`, `g_ulonglong`, `g_bigenum` became const; 1 access wrapped in the statement form `unsafe { ... }`; var global `g_arr3double` kept mutable; earlier review: array global moved back to file scope; stale c-note dropped
// c-note: expected-no-diagnostics upstream. CHECK_ALIGNMENT declares a global
// of each type and static-asserts its alignment. SafeC has no _Static_assert,
// __alignof__ or _Alignof, so the assertions are dropped and only the
// declarations remain. The 64-bit enum value does not fit SafeC's enum, so the
// enumerator is declared without a value.
struct s0 { f0: f64, f1: i32 }

type arr3double = [3]f64;

enum big_enum { x }

var g_double: f64 = 0.0;
const g_longlong: c_longlong = 0;
const g_ulonglong: c_ulonglong = 0;
var g_arr3double: arr3double = [0.0, 0.0, 0.0];
const g_bigenum: big_enum = big_enum.x;

fn main() -> i32 {
    unsafe { if (g_arr3double[0] != 0.0) { return 1;  }}
    return g_bigenum as i32;
}
