// expect: E332 line 3 col 23
// q: Q205
struct S(a: lifetime, b: lifetime) { x: ref(a, i32) }
