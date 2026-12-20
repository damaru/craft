// source: refs/c-testsuite/tests/single-exec/00189.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: yo 24
// run: 42
// c-note: stdout is a C macro with no SafeC spelling, so it is a global of
// the opaque foreign type FILE, zero-filled here; a function pointer type
// cannot spell C's variadic part, so fprintfptr lists the one variadic
// argument the call passes; (*f)(24) is hoisted into v because a nested
// call through a pointer does not parse as an argument; the format string
// goes through a str var because a literal is not coerced when calling
// through a function pointer
extern "C" {
    type FILE;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
}
var stdout: ptr FILE;
fn fred(p: i32) -> i32 { unsafe {
    var r: c_int = printf("yo %d\n", p);
    return 42;
} }
fn main() -> i32 { unsafe {
    var f: ptr ((i32) -> i32) = (&fred) as ptr ((i32) -> i32);
    var s: str = "%d\n";
    var fprintfptr: ptr ((ptr FILE, ptr const c_char, i32) -> c_int) = (&fprintf) as ptr ((ptr FILE, ptr const c_char, i32) -> c_int);
    var v: i32 = (*f)(24);
    var r: c_int = (*fprintfptr)(stdout, raw_ptr(s) as ptr const c_char, v);
    return 0;
} }
