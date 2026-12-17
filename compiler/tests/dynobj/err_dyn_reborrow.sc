// q: Q54 Q135
// expect: E003 line 18
// expect: E003 line 23
// `^d` on a dyn_ref place is E003 (a shared trait object), and `^d` on a
// non-`var` dyn_own place is an exclusive borrow of an immutable place, E003
// (generics.md §5, language.md §7.2).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
    fn bump(self: mut(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
fn buf_bump(self: mut(Buf)) -> i32 { self.n = self.n + 1; return self.n; }
satisfy Writer(Buf) { const value = buf_value; const bump = buf_bump; }

fn from_ref(a: lifetime, d: dyn_ref(a, Writer)) -> i32 {
    var m: dyn_mut(_, Writer) = ^d;
    return m.bump();
}

fn from_own(d: dyn_own(Writer)) -> i32 {
    var m: dyn_mut(_, Writer) = ^d;
    return m.bump();
}

fn main() -> i32 {
    return 0;
}
