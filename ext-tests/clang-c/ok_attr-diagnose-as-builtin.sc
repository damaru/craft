// source: refs/rust/src/llvm-project/clang/test/Sema/attr-diagnose-as-builtin.c
// tags: sema
// review: fixed memcpy2 kept its C pointer return as an i32 descriptor
// c-note: upstream is -verify: diagnose_as_builtin on a variable, missing /
// non-builtin targets, wrong arg counts/indices/types are errors, and calls
// through valid wrappers warn on overflow. SafeC has no such attribute, no
// va_list/varargs, and no ptr parameters that lower, so: valid wrappers
// become integer-returning fns keeping the (dst-ish,src-ish,count) result
// shape with distinct param names (struct S method -> free fn), calls use
// only in-bounds sizes, and every expected-error case becomes a plain fn
// with the same signature (arities kept: 4-param, string-arg-as-int variant
// via i32 literal 0, double first param). The C++ template/overload section
// has no SafeC equivalent and is dropped. Added main (upstream is
// -fsyntax-only, no main). Locals named bufferA/bufferB/src/dst are renamed
// to plain `a`/`b`-style scalars to keep the call shape without pointers.
type size_t = c_ulong;

fn test_memcpy(dst: i32, src: i32, c: i32) -> i32 {
    return c;
}

fn call_test_memcpy() -> i32 {
    var a: i32 = 10;
    var b: i32 = 11;
    var r1: i32 = test_memcpy(b, a, 10);
    return r1;
}

fn failure_function_doesnt_exist() -> void {
}

fn not_a_builtin() -> void {
}

fn failure_not_a_builtin() -> void {
}

fn failure_too_many_parameters(dst: i32, src: i32, count: i32, nothing: i32) -> void {
}

fn failure_too_few_parameters(dst: i32, src: i32) -> void {
}

fn failure_not_an_integer(dst: i32, src: i32, count: i32) -> void {
}

fn failure_not_a_builtin2() -> void {
}

fn failure_parameter_index_bounds(dst: i32, src: i32) -> void {
}

fn failure_parameter_types(dst: f64, src: i32, count: i32) -> void {
}

fn to_redeclare(dst: i32, src: i32, count: i32) -> void {
}

fn use_to_redeclare() -> void {
}

fn error_to_redeclare() -> void {
}

fn memcpy2(dst: i32, src: i32, copy_amount: i32) -> i32 {
    return dst;
}

fn call_memcpy2() -> void {
}

fn failure_type(dest: i32, val: i32, n: i32) -> void {
}

fn mysscanf(strv: i32, fmt: i32) -> i32 {
    return 0;
}

fn warn_mysccanf() -> i32 {
    return mysscanf(0, 0);
}

fn test_memcpy_static(dst: i32, src: i32, c: i32) -> i32 {
    return c;
}

fn call_static_test_memcpy() -> i32 {
    var a: i32 = 10;
    var b: i32 = 11;
    return test_memcpy_static(b, a, 10);
}

fn main() -> i32 {
    var a: i32 = 10;
    var b: i32 = 11;
    if (test_memcpy(b, a, 10) != 10) { return 1; }
    if (call_test_memcpy() != 10) { return 2; }
    if (call_memcpy2_v() != 0) { return 3; }
    if (call_static_test_memcpy() != 10) { return 4; }
    return 0;
}

fn call_memcpy2_v() -> i32 {
    var a: i32 = 10;
    var b: i32 = 11;
    memcpy2(a, b, 10);
    return 0;
}
