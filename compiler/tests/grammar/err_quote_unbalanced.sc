// expect: E104 line 3
fn @ q() -> token {
    return quote { f(1; };
}
