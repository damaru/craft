// expect: E505 line 14
// q: Q135
// A requirement-level const parameter is an own parameter the erased object
// cannot supply; MC-5 names the requirement's parameter rather than an
// operation (generics.md §5).
requirement Fixed(const n: usize, T: type) {
    fn value(self: ref(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
satisfy Fixed(Buf) { const value = buf_value; }

fn bad(a: lifetime, d: dyn_ref(a, Fixed)) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
