// q: Q205
struct S(a: lifetime) {
    x: ref(a, i32),
    y: i32,
}
