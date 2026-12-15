// expect: E104 line 3
comptime fn q() -> token {
    return quote { f(1; };
}
