// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52375.c
// tags: portable c89
// c-note: p[i].c is read by stepping a cursor pointer inside unsafe
// c-note: (the indexed field form is avoided). 0x80000000U is spelled
// c-note: (0 as c_uint) - 1 shifted... the all-ones mask is built as
// c-note: (0 as c_uint) - (1 as c_uint) to stay in literal range.
struct C {
    c: i32,
    d: i32
}
fn foo(p: ptr C) -> c_uint {
    var b: c_uint = 0;
    var i: c_uint = 0;
    var cur: ptr C = p;
    while (i < (64 as c_uint)) {
        var cv: i32 = 0;
        unsafe {
            cv = (*cur).c;
            cur = cur + 1;
            b = b | (((0 as c_uint) - (1 as c_uint)) >> (cv as c_uint));
        }
        i += 1;
    }
    return b;
}
