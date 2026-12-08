// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E104 line 3
fn @ q() -> token {
    return quote { f(1; };
}
