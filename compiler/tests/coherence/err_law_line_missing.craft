// expect: E508 line 11
// q: Q140
// Every law of the requirement needs a theorem line in the satisfaction; a
// type never meets a law silently.
requirement Sort(T: type) {
    fn lt(a: ref(T), b: ref(T)) -> bool;
    theorem refl(a: ref(T)) -> holds(lt(a, a));
}
struct A { x: i32 }
fn a_lt(a: ref(A), b: ref(A)) -> bool { return a.x < b.x; }
satisfy Sort(A) {
    const lt = a_lt;
}
