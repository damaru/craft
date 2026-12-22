// q: Q140
// A satisfaction that lines every law of its requirement is accepted.
requirement Sort(T: type) {
    fn lt(a: ref(T), b: ref(T)) -> bool;
    theorem refl(a: ref(T)) -> holds(lt(a, a));
}

struct A { x: i32 }

fn a_lt(a: ref(A), b: ref(A)) -> bool { return a.x < b.x; }

satisfy Sort(A) {
    const lt = a_lt;
    theorem refl by assume("ok");
}
