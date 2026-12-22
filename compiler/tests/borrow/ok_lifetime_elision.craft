// mode: run
// exit: 10
// q: Q76 Q7
// §10.6 / Q76: elision gives one borrow parameter's result its lifetime, and
// a method receiver `self: ref(T)` / `self: mut(T)` supplies the result
// lifetime when the elided result has no other source.
fn first(x: ref(i32)) -> ref(i32) { return x; }
fn bump(x: mut(i32)) -> mut(i32) { return x; }

struct S { x: i32 }

fn S.get(self: ref(S)) -> ref(i32) { return &self.x; }
fn S.get_mut(self: mut(S)) -> mut(i32) { return ^self.x; }

fn main() -> i32 {
    var a: i32 = 1;
    var b: i32 = 2;
    var s1: S = S { x: 3 };
    var s2: S = S { x: 4 };
    const r: ref(i32) = first(&a);
    var m: mut(i32) = bump(^b);
    const v: ref(i32) = s1.get();
    var w: mut(i32) = s2.get_mut();
    *m = *m + *r;
    *w = *w + *v;
    return *m + *w;
}
