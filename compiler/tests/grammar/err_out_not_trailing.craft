// expect: E114 line 4
// ISS-681: `out` marks trailing output parameters of a requirement; an `out`
// parameter before another input parameter is a syntax error.
requirement R(T: type, out U: type, X: type) { fn f(a: ref(T)) -> U; }
