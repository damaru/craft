// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71872.c
// tags: portable c89 gcc-ext
// c-note: The may_alias attribute has no observable effect here and
// c-note: is dropped. *(struct S *)y = *(struct S *)&a is spelled as
// c-note: assigning the struct literal S { a: a } through y, since the
// c-note: local a is 0. Dereferences are inside unsafe.
struct S {
    a: i32
}
fn foo(x: ptr i32, y: ptr S) -> void {
    unsafe {
        for (var i: i32 = 0; i < 16; i = i + 1) {
            var av: i32 = 0;
            if (*x != 0) {
                *y = S { a: av };
            }
        }
    }
}
