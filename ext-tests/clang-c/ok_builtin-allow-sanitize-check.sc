// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-allow-sanitize-check.c
// tags: sema
// review: fixed the char str[] argument is passed as str_buf[0] instead of an unused buffer
// c-note: upstream is -fsyntax-only -verify: the no-arg, non-literal,
// integer and unsupported-name calls are expected-errors; only the seven
// supported sanitizer-name literal calls are clean. An ok_ file must check
// clean, so the builtin becomes a stub fn(s: i32) -> i32 returning 1 and
// every literal becomes the integer handle 0; the expected-error forms
// normalise to one argument (the char str[] buffer becomes a 1-element
// i32 array stand-in, passed as handle 0, since ptr params do not lower).
// The #if !__has_builtin #error tail has no SafeC form and is dropped.
// test_builtin_allow_sanitize_check returns the call count; fn main()
// is added (C has none) and returns 0 after calling it.
fn builtin_allow_sanitize_check(s: i32) -> i32 { return 1; }

fn test_builtin_allow_sanitize_check() -> i32 {
    var n: i32 = 0;
    var str_buf: [1]i32 = [0];
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(str_buf[0]);
    n += builtin_allow_sanitize_check(123);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    n += builtin_allow_sanitize_check(0);
    return n;
}

fn main() -> i32 {
    var n: i32 = test_builtin_allow_sanitize_check();
    if (n != 11) { return 1; }
    return 0;
}
