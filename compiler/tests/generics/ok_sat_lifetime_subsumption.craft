// q: Q154
// ISS-683 (proposal §4): a bound function may be more general in its lifetimes
// than the operation: `str(static)` outlives every `a`, and the elided
// receiver lifetime accepts `ref(a, Tag)`.  No forwarding wrapper is needed.
requirement Label(T: type) {
    fn label(a: lifetime, self: ref(a, T)) -> str(a);
}

struct Tag { v: i32 }

fn Tag.label(self: &Tag) -> str(static) { return "tag"; }

satisfy Label(Tag) {
    const label = Tag.label;
}

// The same subsumption with a free bound function, which check_sat compares
// directly (a method binding is carried unresolved, see check_sat.c item 4).
requirement Name(T: type) {
    fn name(a: lifetime, x: ref(a, T)) -> str(a);
}

fn tag_name(x: ref(Tag)) -> str(static) { return "tag"; }

satisfy Name(Tag) {
    const name = tag_name;
}

fn main() -> i32 {
    return 0;
}
