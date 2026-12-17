// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/zero-strct-4.c
// tags: portable c89
// c-note: the compound literal (spinlock_t) { .raw_lock = { } } is
// c-note: spelled as a struct aggregate. Writing the var global
// c-note: audit_skb_queue is placed inside unsafe (E401 gate). The
// c-note: dead local list pointer is dropped.
struct raw_spinlock_t { }

struct spinlock_t {
    raw_lock: raw_spinlock_t
}

struct sk_buff_head {
    i: i32,
    lock: spinlock_t
}

var audit_skb_queue: sk_buff_head = sk_buff_head { i: 0, lock: spinlock_t { raw_lock: raw_spinlock_t { } } };

fn audit_init() -> void {
    unsafe {
        audit_skb_queue.lock = spinlock_t { raw_lock: raw_spinlock_t { } };
    }
}
