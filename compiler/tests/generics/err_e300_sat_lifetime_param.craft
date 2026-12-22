// expect: E300 line 15
// q: Q154
// The subsumption direction is enforced (ISS-683): a bound function whose
// parameter is `ref(static, Tag)` accepts only `static` borrows, so it is NOT
// a subtype of an operation that passes `ref(a, Tag)` for an arbitrary `a`.
requirement Poke(T: type) {
    fn poke(a: lifetime, x: ref(a, T)) -> i32;
}

struct Tag { v: i32 }

fn tag_poke(x: ref(static, Tag)) -> i32 { return 0; }

satisfy Poke(Tag) {
    const poke = tag_poke;
}

fn main() -> i32 {
    return 0;
}
