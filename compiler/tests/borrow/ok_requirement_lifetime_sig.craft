// q: Q154
// §10.6/Q154: the elision rules apply to requirement operation signatures.
// The operation `peek(x: ref(T)) -> ref(T)` is elided on both sides, and the
// bound function `tag_peek` is a valid lifetime subtype after elision.
requirement Peek(T: type) {
    fn peek(x: ref(T)) -> ref(T);
}

struct Tag { v: i32 }

fn tag_peek(x: ref(Tag)) -> ref(Tag) { return x; }

satisfy Peek(Tag) { const peek = tag_peek; }

fn main() -> i32 { return 0; }
