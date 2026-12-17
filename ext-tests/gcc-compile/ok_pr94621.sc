// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr94621.c
// tags: portable c99 gcc-ext
// c-note: the flexible array member e[] is widened to [1].
// c-note: The cast to a pointer-to-array of (runtime) m->c
// c-note: columns and double indexing through it are replaced
// c-note: by an element pointer plus arithmetic using the
// c-note: runtime column count (double indexing through a
// c-note: pointer-to-array is E505).
struct S_s {
    c: i32,
    e: [1]i32
}
fn foo(m: ptr S_s, r: i32, c: i32) -> i32 {
    unsafe {
        var base: ptr i32 = (&(*m).e[0]) as ptr i32;
        var cols: i32 = (*m).c;
        var off: i32 = (r * cols) + c;
        return *(base + off);
    }
}
fn bar(a: ptr S_s) -> void {
    foo(a, 0, 0);
}
