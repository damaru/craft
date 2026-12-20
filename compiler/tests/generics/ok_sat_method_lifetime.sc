// mode: run
// exit: 1
// q: Q93 Q128 Q140
// p12 / ISS-692: a requirement operation with a lifetime parameter and a
// method bound by a `satisfy` is found when M4's table-backed SatHost is
// installed.  `method.c` compared the host's `Sat *` with the `satisfy`
// item (`hit != s`) and treated every bound method as missing (E200) once a
// lifetime operation installed M4's host.
pub requirement Error(T: type) {
    fn message(a: lifetime, self: ref(a, T)) -> str(a);
}

enum E { A, B(usize) }

fn E.message(a: lifetime, self: ref(a, E)) -> str(a) {
    return match *self {
        E.A => { "a" }
        E.B(_) => { "b" }
    };
}

satisfy Error(E) { const message = E.message; }

fn main() -> i32 {
    const e: E = E.A;
    const s: str = e.message();
    return s.len as i32;
}
