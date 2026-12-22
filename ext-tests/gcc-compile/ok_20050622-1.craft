// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050622-1.c
// tags: portable c89 needs-cpp
// c-note: the #if is resolved by hand to its first branch
// c-note: (__SCHAR_MAX__ == 127 and __INT_MAX__ >= 2147483647 on
// c-note: the target), so buf has 72*1024*1024 = 75497472 chars;
// c-note: the global struct is renamed s_glob (tag/value clash).
struct S { buf: [75497472]c_char }
var s_glob: S = S { buf: [0, ..] };
extern "C" {
    fn bar(s: S) -> void;
}
fn foo() -> i32 {
    unsafe {
        bar(s_glob);
    }
    return 0;
}
