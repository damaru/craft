// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr88140.c
// tags: portable c99
// c-note: the anonymous typedef structs become named structs a_s and
// c-note: c_s; the zero-length member b[0] is widened to [1] (indexing a
// c-note: [0] member is rejected even in dead code), and the null cast
// c-note: ((c *)0) is spelled with typed null pointer locals.
struct a_s {
}
struct c_s {
    b: [1]ptr a_s
}
fn d() -> void {
    var p: ptr c_s = null;
    var av: ptr a_s = null;
    unsafe {
        (*p).b[0 as usize] = av;
    }
}
