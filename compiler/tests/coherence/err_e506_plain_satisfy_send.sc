// expect: E506 line 7
// q: Q57
// Send is answered structurally; only `unsafe satisfy Send` may add a table
// entry, so a plain `satisfy Send` is rejected.
struct A { x: i32 }

satisfy Send(A) { }
