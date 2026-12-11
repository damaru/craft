// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/sys_format.c
// tags: portable needs-cpp c89
// c-note: __attribute__((format(printf,1,2))) has no SafeC equivalent and is dropped; foo declared as a hand-written variadic extern. USE_SYSTEM_FORMATS/format.h is mingw-only and resolved by hand (no macro used in the body).
const FMT: str = "%I64d %I32d %ld %d\n";
extern "C" {
    fn foo(fmt: ptr const c_char, ...) -> void;
}
fn bar(v1: c_longlong, v2: c_long, v3: i32) -> void {
    foo(raw_ptr(FMT) as ptr const c_char, v1, v2, v2, v3);
}
fn main() -> i32 {
    return 0;
}
