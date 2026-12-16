// expect: E506 line 8
// q: Q85 Q185
// The prelude's forwarding satisfaction `Iterator(mut(I), T)` covers every
// `mut` iterator: a user `satisfy Iterator(mut(a, X), u8)` overlaps it, so
// E506 (language §8.5, Q185).
struct X { n: i32 }

satisfy(a: lifetime, T: type) Iterator(mut(a, X), T) { }
