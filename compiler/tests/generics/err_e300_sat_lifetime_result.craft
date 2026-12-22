// expect: E300 line 15
// q: Q154
// The subsumption direction is enforced (ISS-683): a bound function that
// returns `str(a)` (borrowed from its parameter) is NOT a subtype of an
// operation whose result is `str(static)`: nothing outlives `static`.
requirement Name(T: type) {
    fn name(a: lifetime, x: ref(a, T)) -> str(static);
}

struct Tag { v: i32 }

fn tag_name(a: lifetime, x: ref(a, Tag)) -> str(a) { return "tag"; }

satisfy Name(Tag) {
    const name = tag_name;
}

fn main() -> i32 {
    return 0;
}
