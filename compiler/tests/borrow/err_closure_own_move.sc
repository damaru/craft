// q: Q84
// expect: E002 line 11
// §10.2/§10.6: an `own` closure moves a non-Copy captured value (here the
// struct with an `own` field) into its environment. Using the captured
// variable after the closure literal is a use of a moved value, E002.
struct S { o: own(i32) }

fn main() -> i32 {
    const s: S = S { o: box(1) };
    const f: own(() -> i32) = () use [s] -> i32 => { const t: S = s; *t.o };
    const v: S = s;
    return f() + *v.o;
}
