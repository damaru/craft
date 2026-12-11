// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr80619.c
// tags: portable needs-libc
// c-note: dg-do compile -Wall; __attribute__((format(__gcc_diag__,1,2))) dropped (SafeC has none). All eight mismatched %l[lsdoux] calls with an int literal kept verbatim (checker does not format-check variadics). main added (compile-only file).
extern "C" {
    fn T(fmt: ptr const c_char, ...) -> c_int;
}
fn test_suggested_modifier() -> void {
    var f1: str = "%ld";
    var f2: str = "%li";
    var f3: str = "%lu";
    var f4: str = "%lx";
    var f5: str = "%lli";
    var f6: str = "%llo";
    var f7: str = "%llu";
    var f8: str = "%llx";
    T(raw_ptr(f1) as ptr const c_char, 0);
    T(raw_ptr(f2) as ptr const c_char, 0);
    T(raw_ptr(f3) as ptr const c_char, 0);
    T(raw_ptr(f4) as ptr const c_char, 0);
    T(raw_ptr(f5) as ptr const c_char, 0);
    T(raw_ptr(f6) as ptr const c_char, 0);
    T(raw_ptr(f7) as ptr const c_char, 0);
    T(raw_ptr(f8) as ptr const c_char, 0);
}
fn main() -> i32 {
    return 0;
}
