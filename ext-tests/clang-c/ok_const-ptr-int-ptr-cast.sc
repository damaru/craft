// source: refs/rust/src/llvm-project/clang/test/Sema/const-ptr-int-ptr-cast.c
// tags: sema
// review: fixed the write of the `a` global inside a statement-form `unsafe` block (ISS-173 E401)
// c-note: expected-no-diagnostics upstream. The C test round-trips a pointer
// through uintptr_t: char *a = (void*)(uintptr_t)(void*)&a. SafeC has no
// pointer-to-integer cast and no self-referential file-scope initialiser, so
// the pointer value is kept in a ptr u8 (char * is ptr u8 because str
// indexing is u8) and the uintptr_t round trip is recorded in a comment.
type uintptr_t = usize;

var a: ptr u8 = null;

fn main() -> i32 {
    // C: a = (void*)(uintptr_t)(void*)&a;
    var buf: [1]u8 = [0];
    // writing the `a` global needs `unsafe` (ISS-173 E401)
    unsafe {
        a = raw_ptr(buf);
    }
    return 0;
}
