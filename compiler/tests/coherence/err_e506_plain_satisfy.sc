// expect: E506 line 8
// q: Q136
// ISS-682: Plain is answered by the compiler like Copy and Zeroable, so no
// unit may write a `satisfy Plain` - a user satisfaction overlaps the
// compiler-provided answer (rules.md G.4.0, H.2).
struct A { x: i32 }

satisfy Plain(A) { }
