// expect: E505 line 14
// q: Q135
// A trait object is built from a single-type-parameter requirement: a
// two-parameter requirement is E505 "multi-parameter requirement" (Open
// question 8 reading of generics.md §5 `dyn_bound`).
requirement Pair(T: type, U: type) {
    fn first(self: ref(T)) -> i32;
}

struct P { x: i32 }
fn p_first(self: ref(P)) -> i32 { return self.x; }
satisfy Pair(P, P) { const first = p_first; }

fn bad(a: lifetime, d: dyn_ref(a, Pair)) -> i32 { return 0; }
