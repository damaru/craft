// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40964.c
// tags: portable c89 gcc-ext
// c-note: __restrict qualifiers are dropped (no SafeC spelling).
struct alloc2 {
    bla: i32,
    data: ptr c_char,
    data2: ptr c_char
}
var b: alloc2 = alloc2 { bla: 0, data: null, data2: null };
fn f() -> ptr c_char {
    unsafe {
        return b.data;
    }
    return null;
}
