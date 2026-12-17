// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-20.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so foo
// c-note: takes the sole variadic unsigned long long (16LL from the
// c-note: sole call through bar) as a plain c_ulonglong parameter.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(v: c_ulonglong) -> void {
    if (v != (16 as c_ulonglong)) {
        abort();
    }
    return;
}
fn bar(c: c_char, d: c_char, v: c_ulonglong) -> void {
    foo(v);
    return;
}
fn main() -> i32 {
    bar(0 as c_char, 0 as c_char, 16 as c_ulonglong);
    exit(0);
    return 0;
}
