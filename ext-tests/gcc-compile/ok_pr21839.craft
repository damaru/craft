// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21839.c
// tags: portable c89
// c-note: the compound-literal assignment is spelled as a struct
// c-note: value assignment through the pointer inside unsafe.
struct spinlock_t {
}
struct seqlock_t {
    sequence: c_uint,
    lock: spinlock_t
}
fn ext3_new_inode(rsv_seqlock: ptr seqlock_t) -> void {
    unsafe {
        *rsv_seqlock = seqlock_t { sequence: 0, lock: spinlock_t { } };
    }
}
