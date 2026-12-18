// q: Q140
// expect: E010 line 9
// Q140/§7.5: a temporary owner lives only to the end of its enclosing
// statement and there is no binding extension. A borrow of `*make()` stored
// in `r` and then returned outlives the temporary's scope, so it is E010.
fn make() -> own(i32) { return box(1); }

fn leak(a: lifetime, x: ref(a, i32)) -> ref(a, i32) {
    const r: ref(i32) = &*make();
    return r;
}

fn main() -> i32 { return 0; }
