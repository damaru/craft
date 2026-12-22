// An imported requirement's parameters, a struct's `where` and a generic
// function's `where` all have to survive the .sci boundary (SW-1).
pub requirement Q(T: type) { fn g(a: ref(T)) -> bool; }
pub struct Cell(T: type) where Q(T) { pub v: T }
pub fn check(T: type, a: ref(T)) -> bool where Q(T) { return true; }
