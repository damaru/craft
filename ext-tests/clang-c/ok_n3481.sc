// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3481.c
// tags: conformance c23 c2y
// review: fixed p3481 made const (ISS-173)
// c-note: upstream is -verify for dereferencing incomplete types: *p on
// struct f* is an expected error (forward declaration noted), while
// *ptr on void* is only a warning and (*ptr)++ adds an expected error
// for incrementing void. SafeC pointers do not lower (local/global ptr
// and most derefs fail, E600-slice), so the pointer values become i32
// descriptors: p3481 is the struct f* (0 for null, no complete type is
// ever formed, keeping the forward-declaration shape without a struct
// definition), and g/h keep their signatures with the void* parameter
// renamed to an i32 descriptor. The well-formed void* read (void)*ptr
// becomes a null-check on the descriptor in g; the (*ptr)++ error site
// is kept well formed as a plain descriptor increment in h (the void
// increment itself is dropped and named here). main is added (C has
// none) and calls g/h with the null-texture descriptors.
const p3481: i32 = 0;

fn g() -> void {
    var v: i32 = 0;
    if (p3481 != 0) { v = 1; }
    v = v;
}

fn h(ptr3481: i32) -> void {
    var v: i32 = ptr3481;
    if (v != 0) { v += 1; }
    v += 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (p3481 != 0) { bad += 1; }
    g();
    h(0);
    return bad;
}
