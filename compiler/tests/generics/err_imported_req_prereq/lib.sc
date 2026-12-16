// `R(T)` requires `Q(T)`; both are declared in lib.sc.
pub requirement Q(T: type) { fn g(a: ref(T)) -> bool; }
pub requirement R(T: type) where Q(T) { fn f(a: ref(T)) -> bool; }
