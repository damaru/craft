// expect: E601 line 4
// A compile-time index is bounds-checked against the constant array (E601).
const A: [3]i32 = [1, 2, 3];
const X: i32 = A[5];
