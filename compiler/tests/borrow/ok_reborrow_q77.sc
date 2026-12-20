// mode: run
// q: Q77 Q122 Q26 Q28
// §10.4/Q77: `&p` on `p: ref(i32)` is `p` itself (a Copy shared view), and an
// exclusive view `m: mut(i32)` passed directly as a call argument of the same
// exclusive type is implicitly reborrowed for the call; writing `^m` is the
// explicit reborrow. After either call `m` is still usable.
fn bump(x: mut(i32)) -> void { *x = *x + 1; }

fn ref_copy() -> i32 {
    var x: i32 = 1;
    const p: ref(i32) = &x;
    const q: ref(i32) = &p;
    return *q + *p;
}

fn shared_reborrow_reads() -> i32 {
    var x: i32 = 1;
    var m: mut(i32) = ^x;
    const r: ref(i32) = &m;
    const a: i32 = *m;
    const b: i32 = *r;
    return a + b;
}

fn q77() -> i32 {
    var x: i32 = 1;
    var m: mut(i32) = ^x;
    bump(m);
    bump(^m);
    *m = 5;
    return *m;
}

fn main() -> i32 { return 0; }
