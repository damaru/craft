// expect: E507 line 7
// q: Q57
// `unsafe satisfy Send` keeps the declared type itself as first argument;
// own(Vec(i32)) is a wrapper, so it is E507 even in Vec's own unit.
struct Vec(T: type) { x: T }

unsafe satisfy Send(own(Vec(i32))) { }
