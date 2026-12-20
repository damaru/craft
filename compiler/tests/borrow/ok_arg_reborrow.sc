// mode: run
// exit: 5
// q: Q77 Q81 Q122
// Implicit reborrow of an exclusive view at a call (Q77): passing `m` of
// type `mut(i32)` directly to a `mut(i32)` parameter reborrows it for the
// call instead of moving it, so `m` stays usable afterwards.
fn use_view(m: mut(i32)) -> i32 {
    return *m;
}

fn f() -> i32 {
    var x: i32 = 1;
    var m: mut(i32) = ^x;
    const a: i32 = use_view(m);
    const b: i32 = use_view(m);
    *m = 3;
    return a + b + *m;
}

fn main() -> i32 {
    return f();
}
