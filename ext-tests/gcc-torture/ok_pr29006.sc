// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29006.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the __packed__ attribute is dropped: this test observes
// c-note: only the field store (no sizeof, offset or alignment check),
// c-note: so the plain struct spelling is equivalent here. ~0ULL is
// c-note: composed as 0 - 1 in c_ulonglong. The field write through
// c-note: the parameter goes through a local pointer copy in unsafe.
struct s_packed { c: c_char, x: c_ulonglong }
fn foo(sp: ptr s_packed) -> void {
    var p: ptr s_packed = sp;
    unsafe {
        (*p).x = 0 as c_ulonglong;
    }
}
fn main() -> i32 {
    var s: s_packed = s_packed { c: 1 as c_char, x: (0 as c_ulonglong) - (1 as c_ulonglong) };
    foo((&s) as ptr s_packed);
    if (s.x != (0 as c_ulonglong)) {
        return 1;
    }
    return 0;
}
