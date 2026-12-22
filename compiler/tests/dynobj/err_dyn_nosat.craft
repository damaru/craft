// q: Q54 Q135
// expect: E505 line 16
// Coercion to a trait object needs the payload to satisfy the requirement
// (generics.md §5); `NoSat` has no Writer satisfaction, so E505 (H.4).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
}

struct Buf { n: i32 }
struct NoSat { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
satisfy Writer(Buf) { const value = buf_value; }

fn run_all() -> i32 {
    const x: NoSat = NoSat { n: 1 };
    const d: dyn_ref(_, Writer) = &x;
    return 0;
}

fn main() -> i32 {
    return 0;
}
