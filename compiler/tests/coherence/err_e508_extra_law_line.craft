// expect: E508 line 13
// q: Q140
// A satisfaction may line only the laws its requirement declares.
requirement Sort(T: type) {
    fn lt(a: ref(T), b: ref(T)) -> bool;
    theorem refl(a: ref(T)) -> holds(lt(a, a));
}
struct A { x: i32 }
fn a_lt(a: ref(A), b: ref(A)) -> bool { return a.x < b.x; }
satisfy Sort(A) {
    const lt = a_lt;
    theorem refl by assume("ok");
    theorem ghost by assume("extra");
}
