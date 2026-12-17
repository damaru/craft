// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/zero-strct-3.c
// tags: portable c89
// c-note: writing the var global audit_skb_queue is placed inside
// c-note: unsafe (E401 gate). The dead local list pointer is dropped.
struct spinlock_t { }

struct sk_buff_head {
    i: i32,
    lock: spinlock_t
}

var audit_skb_queue: sk_buff_head = sk_buff_head { i: 0, lock: spinlock_t { } };

fn audit_init() -> void {
    var a: spinlock_t = spinlock_t { };
    unsafe {
        audit_skb_queue.lock = a;
    }
}
