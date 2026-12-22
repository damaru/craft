// expect: E325 line 4
// q: Q199
// A cyclic typeof in a compound parameter type must be rejected, not recurse.
fn f(x: ptr(typeof(x))) -> void {
    const _ = x;
}
