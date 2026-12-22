// expect: E321 line 14
// q: Q155
// M4b B25: a type that satisfies `Deref` may not declare a method with a
// `self` receiver; its operations are qualified associated functions
// (language.md §6.7, §7.2, instruction ISS-675 #3: reported exactly once).
struct Wrap { inner: i32 }

fn wrap_deref(self: ref(Wrap)) -> ref(i32) {
    return &self.inner;
}

satisfy Deref(Wrap, i32) { const deref = wrap_deref; }

fn Wrap.extra(self: ref(Wrap)) -> i32 { return self.inner; }

fn main() -> i32 { return 0; }
