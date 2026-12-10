// q: Q205
enum E(a: lifetime) {
    A(ref(a, i32)),
    B,
}
