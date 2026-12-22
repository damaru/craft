// source: refs/rust/src/llvm-project/clang/test/Sema/PR28181.c
// tags: sema
// review: fixed E401: `lock` is read-only so it is `const`; the mutated struct global stays `var` and its write/read are statement-form `unsafe`
// c-note: upstream expects two `use of undeclared identifier 'lock'` errors.
// An ok_ test must check clean, so `lock` is declared as a global and the two
// functions keep the same operations (assign to the struct, add to it). main
// is added for the run-mode area.
struct spinlock_t {
    lock: i32,
}

var audit_skb_queue: spinlock_t = spinlock_t { lock: 0 };
const lock: i32 = 1;

fn fn1() -> void {
    unsafe { audit_skb_queue = spinlock_t { lock: lock }; }
}

fn fn2() -> void {
    unsafe { audit_skb_queue.lock + lock; }
}

fn main() -> i32 {
    fn1();
    fn2();
    return 0;
}
