// expect: E507 line 7
// q: Q75
// Drop describes the representation of its type, so the first argument must
// be the declared type itself: a wrapper is E507 even in the type's own unit.
struct Vec(T: type) { x: T }

satisfy Drop(ref(Vec(i32))) { }
