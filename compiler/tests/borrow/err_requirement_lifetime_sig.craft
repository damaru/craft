// q: Q154
// expect: E300 line 15
// §10.6/Q154: a satisfaction's bound function must be a lifetime subtype of
// the operation. An operation returning `ref(static, T)` accepts only a
// function that can produce a static borrow; `tag_get` returns the input
// lifetime `a`, so it is less general and E300 is reported at the binding.
requirement Peek(T: type) {
    fn peek(x: ref(T)) -> ref(static, T);
}

struct Tag { v: i32 }

fn tag_peek(x: ref(Tag)) -> ref(Tag) { return x; }

satisfy Peek(Tag) { const peek = tag_peek; }

fn main() -> i32 { return 0; }
