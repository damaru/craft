// expect: E505 line 13
// q: Q135 Q175
// An operation with its own type parameter (Q175) is not object safe: a
// vtable entry cannot be monomorphised per payload (generics.md §5).
requirement Span(T: type) {
    fn measure(U: type, self: ref(T), u: ref(U)) -> usize;
}

struct Line { n: usize }
fn line_measure(U: type, self: ref(Line), u: ref(U)) -> usize { return self.n; }
satisfy Span(Line) { const measure = line_measure; }

fn bad(a: lifetime, d: dyn_ref(a, Span)) -> usize {
    return 0;
}
