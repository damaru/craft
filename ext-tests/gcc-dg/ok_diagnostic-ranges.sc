// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/diagnostic-ranges.c
// tags: portable needs-cpp needs-libc
// c-note: dg tests -fdiagnostics-show-caret ranges for format warnings
// c-note: (mismatched types, field width/precision, flags, embedded
// c-note: NUL, macros, non-contiguous and hex/octal strings). SafeC has
// c-note: no format checking, so every warned-about call type-checks as
// c-note: written. #include "format.h" resolved by hand;
// c-note: __builtin_printf/__builtin_sprintf lose the prefix (as in
// c-note: ok_builtin-1.sc); strfmon is declared by hand; adjacent
// c-note: string literals are joined by hand (SafeC has no literal
// c-note: concatenation, E114) with \151 resolved to i (SafeC rejects
// c-note: \151, E100; \045 stays verbatim); u8"" prefix dropped;
// c-note: (long)0 becomes a zero c_long variable (bare 0 as c_long is
// c-note: E314); INT_FMT/PRIu32/FMT_STRING macros
// c-note: expanded by hand. main added (compile-only C file, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn strfmon(s: ptr c_char, maxsize: usize, fmt: ptr const c_char, ...) -> usize;
}
fn test_mismatching_types(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello %i", msg);
    var r1: c_int = printf("hello %s", 42);
    var zero_long: i32 = 0;
    var r2: c_int = printf("hello %i", zero_long as c_long);
    return;
}
fn test_multiple_arguments() -> void {
    var r0: c_int = printf("arg0: %i  arg1: %s arg 2: %i", 100, 101, 102);
    return;
}
fn test_multiple_arguments_2(i: i32, j: i32) -> void {
    var r0: c_int = printf("arg0: %i  arg1: %s arg 2: %i", 100, i + j, 102);
    return;
}
fn multiline_format_string() -> void {
    var r0: c_int = printf("before the fmt specifier%dafter the fmt specifier");
    return;
}
fn test_oct(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello \045i", msg);
    return;
}
fn test_multiple(msg: ptr const c_char) -> void {
    var r0: c_int = printf("prefix\x25isuffix", msg);
    return;
}
fn test_u8(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello %i", msg);
    return;
}
fn test_param(long_i: c_long, long_j: c_long) -> void {
    var r0: c_int = printf("foo %s bar", long_i + long_j);
    return;
}
fn test_field_width_specifier(l: c_long, i1: i32, i2: i32) -> void {
    var r0: c_int = printf(" %*.*d ", l, i1, i2);
    return;
}
fn test_field_width_specifier_2(d: ptr c_char, foo: c_long, bar: c_long) -> void {
    var r0: c_int = sprintf(d, " %*ld ", foo, foo);
    var r1: c_int = sprintf(d, " %*ld ", foo + bar, foo);
    return;
}
fn test_field_precision_specifier(d: ptr c_char, foo: c_long, bar: c_long) -> void {
    var r0: c_int = sprintf(d, " %.*ld ", foo, foo);
    var r1: c_int = sprintf(d, " %.*ld ", foo + bar, foo);
    return;
}
fn test_spurious_percent() -> void {
    var r0: c_int = printf("hello world %");
    return;
}
fn test_empty_precision(s: ptr c_char, m: usize, d: f64) -> void {
    var r0: usize = strfmon(s, m, "%#.5n", d);
    var r1: usize = strfmon(s, m, "%#5.n", d);
    return;
}
fn test_repeated(i: i32) -> void {
    var r0: c_int = printf("%++d", i);
    return;
}
fn test_conversion_lacks_type() -> void {
    var r0: c_int = printf(" %h");
    return;
}
fn test_embedded_nul() -> void {
    var r0: c_int = printf(" \0 ");
    return;
}
fn test_macro(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello %i world", msg);
    return;
}
fn test_macro_2(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello %u world", msg);
    return;
}
fn test_macro_3(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello %i world", msg);
    return;
}
fn test_macro_4(msg: ptr const c_char) -> void {
    var r0: c_int = printf("hello %i world\n", msg);
    return;
}
fn test_non_contiguous_strings() -> void {
    var r0: c_int = printf(" %d ", 0.5);
    return;
}
fn test_const_arrays() -> void {
    const a: str = " %d ";
    var r0: c_int = printf(raw_ptr(a) as ptr const c_char, 0.5);
    return;
}
fn main() -> i32 {
    return 0;
}
