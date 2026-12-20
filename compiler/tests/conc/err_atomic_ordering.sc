// M9b: E318 invalid constant memory ordering on Atomic.load and Atomic.store.
// expect: E318 line 22
// expect: E318 line 23
// q: Q125 Q162

enum Ordering {
    Relaxed,
    Acquire,
    Release,
    AcqRel,
    SeqCst,
}

struct Atomic {
    v: u64,
}

fn Atomic.load(self: ref(Atomic), ord: Ordering) -> u64 { return self.v; }
fn Atomic.store(self: ref(Atomic), v: u64, ord: Ordering) -> void { }

fn bad(a: ref(Atomic)) -> u64 {
    const x: u64 = a.load(Ordering.Release);
    a.store(x, Ordering.Acquire);
    return x;
}

fn main() -> i32 { 0 }
