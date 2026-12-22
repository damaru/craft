// A requirement declared in one unit and satisfied in another (SW-1).
// Its parameters, operations and prerequisite must cross the .sci boundary.
pub requirement Q(T: type) { fn g(a: ref(T)) -> bool; }
pub requirement R(T: type) where Q(T) { fn f(a: ref(T)) -> bool; }
