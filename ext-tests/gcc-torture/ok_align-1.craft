// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/align-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the aligned(16) typedef new_int is unused and dropped;
// c-note: sizeof(struct S) becomes sizeof(S).
struct S { x: i32 }
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    if (sizeof(S) != sizeof(i32)) {
        abort();
    }
    return 0;
}
