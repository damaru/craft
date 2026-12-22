// q: Q122 Q83
// §10.1 (spec/borrow-checker.md): "`const` on an `own(T)` binding is deep:
// `const p: own(T)` forbids `^p`, field writes `p.f = v`, and `self: mut(T)`
// method calls.  Only `var p: own(T)` permits mutation of the owned `T`."  A
// parameter is immutable unless marked `var` (§9.1), so the writes below are
// rejected — as a deep-`const` error naming the owned place, which is what
// ISS-174 was about: the message used to say "cannot assign to an immutable
// binding" about a binding that is never assigned.  The verdict stays E003 and
// is not E400: an `own` is not on §12.3's unsafe list, so `unsafe` cannot buy
// the write (only `var` can).  The last case is a different rule on the same
// code: a write through a shared borrow of the owner is E003 of §10.4
// ("writing through a `ref(T)` borrow") and keeps its own wording.
// expect: E003 line 20 col 33
// expect: E003 line 22 col 39
// expect: E003 line 26 col 5
// expect: E003 line 31 col 6
// expect: E003 line 35 col 5
struct S { x: i32 }

fn param(o: own(i32)) -> void { *o = 1; }

fn param_struct(o: own(S)) -> void { o.x = 1; }

fn const_local() -> void {
    const p: own(i32) = box(1);
    *p = 2;
}

fn const_local_struct() -> void {
    const p: own(S) = box(S { x: 1 });
    p.x = 2;
}

fn shared(r: ref(own(i32))) -> void {
    **r = 1;
}

fn main() -> i32 { return 0; }
